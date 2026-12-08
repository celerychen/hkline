#include "InputController.h"
#include "AppState.h"
#include "platform/fs_util.h"
#include "IndicatorManager.h"
#include "KeyboardWizard.h"
#include "Painter.h"
#include "AppMenu.h"
#include "FormulaManager.h"
#include "LocalDataLoader.h"
#include "TdxDayLoader.h"
#include "CapitalStore.h"
#include <windowsx.h>
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <cwchar>
#include <cwctype>

namespace input_controller {

// UTF-8 -> 宽字符（路径拼接用；不能拿 std::string 的迭代器去构造 wstring，
// 那样会跨两个临时对象取 begin/end，是未定义行为）
static std::wstring Utf8ToWide(const std::string& text) { return plat::Utf8ToWide(text); }

// 通用垂直缩放：给定 pane 的 top/bottom 与当前量程 (vmin,vmax)，
// 以 yAnchor 为锚点缩放 factor（>1 放大=量程变窄），返回新量程。
// 与 ChartView::VZoomAtPixel 同源，但作用于任意副图 Y 轴（任务 #83）。
static void VZoomRange(float top, float bottom, float vmin, float vmax,
                       float yAnchor, float factor, float& out_min, float& out_max) {
    float range = vmax - vmin;
    if (range <= 0.f) range = 1.f;
    float h = (bottom - top) > 1e-6f ? (bottom - top) : 1e-6f;
    float f = (yAnchor - top) / h;
    f = std::clamp(f, 0.f, 1.f);
    float anchor = vmax - f * range;        // YToValue(yAnchor) 反推
    float newRange = range / factor;
    out_min = anchor - (1.f - f) * newRange;
    out_max = anchor + f * newRange;
}

// ---- 参数输入框（用户直接填写数值）----
// 进入编辑态：按行的类型预填当前值。
// 只有数值型（Int / Float）和 PeriodList 的某一项才进文本编辑态；
// Bool 走点击切换，Enum 走候选弹层。
static void BeginParamEdit(AppState& state, int row) {
    const int catalog = state.param_panel_catalog;
    if (catalog < 0 || row < 0) return;
    if (row >= (int)state.param_row_bindings.size()) return;

    const AppState::ParamRowBinding& binding = state.param_row_bindings[(size_t)row];
    const indicator_catalog::ParamSet& set = state.indicator_params[(size_t)catalog];
    if ((size_t)binding.param_index >= set.slots.size()) return;
    const indicator_catalog::ParamSlot& slot = set.slots[(size_t)binding.param_index];

    if (binding.kind == (int)indicator_catalog::ParamType::Int ||
        binding.kind == (int)indicator_catalog::ParamType::Float) {
        state.param_edit_catalog = catalog;
        state.param_edit_row = row;
        state.param_edit_text.clear();                 // 点开即清空：旧值不参与拼接
        state.param_edit_prev_num = slot.num;          // 快照：放弃编辑时回滚
        state.param_edit_any = false;
        state.param_edit_digit = false;
    } else if (binding.kind == (int)indicator_catalog::ParamType::PeriodList) {
        if (binding.item_index < 0 || binding.item_index >= (int)slot.list.size()) return;
        state.param_edit_catalog = catalog;
        state.param_edit_row = row;
        state.param_edit_text.clear();                 // 同上：点开即清空
        state.param_edit_prev_item = slot.list[(size_t)binding.item_index];   // 快照
        state.param_edit_any = false;
        state.param_edit_digit = false;
    }
    // Bool / Enum 不进文本编辑态
}

// 解析输入框文本并立即应用（夹到合法范围）；无法解析则保留原值
static void ApplyParamEditText(AppState& state) {
    const int catalog = state.param_edit_catalog;
    const int row     = state.param_edit_row;
    if (catalog < 0 || row < 0) return;
    if (row >= (int)state.param_row_bindings.size()) return;
    if (state.param_edit_text.empty()) return;

    const AppState::ParamRowBinding& binding = state.param_row_bindings[(size_t)row];
    indicator_manager::SetSlotFromText(state, catalog, binding.param_index,
                                        binding.item_index, state.param_edit_text);
}

static void CommitParamEdit(AppState& state) {
    ApplyParamEditText(state);
    indicator_manager::ResetParamEdit(state);
}

// 枚举参数：点击后弹出候选列表（与主菜单同一套 Win32 机制）
static void ShowEnumPicker(AppState& state, int param_index, HWND hwnd) {
    const int catalog = state.param_panel_catalog;
    if (catalog < 0 || param_index < 0) return;
    const std::vector<indicator_catalog::ParamSpec>& schema = indicator_catalog::ParamSchema(catalog);
    if ((size_t)param_index >= schema.size()) return;
    const indicator_catalog::ParamSpec& spec = schema[(size_t)param_index];
    if (spec.type != indicator_catalog::ParamType::Enum || spec.enum_opts.empty()) return;

    HMENU menu = CreatePopupMenu();
    for (size_t i = 0; i < spec.enum_opts.size(); ++i) {
        AppendMenuW(menu, MF_STRING, 1000 + (int)i, spec.enum_opts[i].c_str());
    }
    POINT pt;
    GetCursorPos(&pt);          // GetMessagePos 返回的是打包的 DWORD，需拆成 POINT
    const int choice = TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_RETURNCMD | TPM_RIGHTBUTTON,
                                      pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(menu);
    if (choice >= 1000 && choice < 1000 + (int)spec.enum_opts.size()) {
        indicator_manager::SetSlotEnum(state, catalog, param_index,
                                       spec.enum_opts[(size_t)(choice - 1000)]);
    }
}

// 缩放：与通达信一致，**光标本来在哪根 K 线，缩放后仍然停在那根**。
// 做法：① 优先以「光标所在 K 线」的像素位置作为缩放锚点（而不是屏幕中心/鼠标像素，
//        这样该 K 线在缩放前后保持在同一屏幕位置，索引不变）；
//      ② 缩放后把十字光标重新锚定到该 K 线的新像素位置。
// fallback_x 用于光标不在可视区（例如鼠标停在顶部工具条上）时退化成原来的锚点。
static void ZoomKeepingCursor(AppState& state, float fallback_x, float factor) {
    ChartView& view = state.view();
    float anchor_x = fallback_x;
    if (state.cursor_index >= view.FirstVisibleIndex() &&
        state.cursor_index <= view.LastVisibleIndex()) {
        anchor_x = view.IndexToX((float)state.cursor_index);
    }
    view.ZoomAtPixel(anchor_x, factor);

    if (state.cursor_index >= 0) {
        // 缩放后同一根 K 线的像素位置已经变了，光标必须跟着挪，否则就"跑"到别的 K 线上
        view.SetCrosshair(view.IndexToX((float)state.cursor_index), state.cursor_y);
    }
    indicator_manager::RebuildCost(state);   // 可见价格轴变了 → 重采样筹码
    indicator_manager::UpdateAutoLevel(state, factor < 1.f);   // 极远缩放：自动聚合（缩小升档/放大还原）
}

// 公开入口：锚点退化为绘图区中心（键盘缩放、自动化验证用）
void ZoomKeepingCursor(AppState& state, float factor) {
    const float center_x = state.view().PlotLeft() + state.view().PlotWidth() * 0.5f;
    ZoomKeepingCursor(state, center_x, factor);
}

LRESULT HandleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {    AppState& state = AppState::Get();

    switch (msg) {
    case WM_SIZE: {
        state.client_w = LOWORD(lp);
        state.client_h = HIWORD(lp);
        state.renderer().Resize((UINT)state.client_w, (UINT)state.client_h);
        if (state.client_w > 0 && state.client_h > 0) {
            // 在 plot rect 改变前，记录当前可见根数与右边缘锚点
            const float oldPlotW   = state.view().PlotWidth();
            const float oldBarW    = state.view().BarWidth();
            const float rightAnchor = state.view().XToIndex(state.view().PlotRight());
            const int visible = (oldBarW > 1e-6f && oldPlotW > 1e-6f)
                                   ? std::max(1, (int)std::round(oldPlotW / oldBarW))
                                   : 0;
            state.view().SetViewport(state.client_w, state.client_h);
            indicator_manager::LayoutPanes(state, state.client_w, state.client_h);
            if (visible > 0) state.view().Reflow(visible, rightAnchor);
            state.view().RecalcPriceRange();
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_CHAR: {
        if (state.param_edit_row >= 0) {
            // 参数输入框编辑态：只接受数字与小数点，退格删除；即时生效
            const wchar_t ch = (wchar_t)wp;
            if (ch == L'\b') {
                if (!state.param_edit_text.empty()) {
                    state.param_edit_any = true;
                    state.param_edit_text.pop_back();
                    ApplyParamEditText(state);
                }
            } else if (std::iswdigit((wint_t)ch) || ch == L'.') {
                // 首次键入替换掉预填的旧值（等同"全选后输入"），
                // 免得 "0.07" 被追加成 "0.070.12"
                if (!state.param_edit_any) state.param_edit_text.clear();
                state.param_edit_any = true;
                if (std::iswdigit((wint_t)ch)) state.param_edit_digit = true;
                state.param_edit_text.push_back(ch);
                ApplyParamEditText(state);
            }
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        keyboard_wizard::HandleCommandChar(state, (wchar_t)wp);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_KEYDOWN: {
        // 参数输入框编辑态优先：回车确认、Esc 取消，其余键交给 WM_CHAR
        if (state.param_edit_row >= 0) {
            if (wp == VK_RETURN) {
                CommitParamEdit(state);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (wp == VK_ESCAPE) {
                // Esc = 取消：本次编辑动过文本 -> 回滚到编辑前的值、面板留着；
                // 只是点开了输入框却什么都没输 -> 直接关掉面板（省一次按键）
                if (state.param_edit_any) indicator_manager::RevertParamEdit(state);
                else                      indicator_manager::CloseParamPanel(state);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            break;      // 数字 / 退格等由 WM_CHAR 处理
        }

        if (state.palette_active) {
            // 键盘精灵激活时：方向键只在候选列表里上下选，Esc 关闭
            if (wp == VK_DOWN) {
                if (state.palette_sel + 1 < (int)state.palette_matches.size()) ++state.palette_sel;
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (wp == VK_UP) {
                if (state.palette_sel > 0) --state.palette_sel;
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (wp == VK_ESCAPE) {
                keyboard_wizard::PaletteClose(state);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            // 其它键交给下面的视图态处理（字母键由 WM_CHAR 处理键盘精灵输入）
        }

        // 参数面板打开但没在编辑输入框：Esc 直接关闭面板（不用去点右上角 ×）
        if (wp == VK_ESCAPE && state.param_panel_catalog >= 0) {
            indicator_manager::CloseParamPanel(state);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        // 视图态：方向键缩放 / 移动光标，与通达信一致
        //   ↑ 放大（可见根数减少、柱变宽）  ↓ 缩小（绕屏幕中心为锚点）
        //   ←/→ 移动十字光标：光标在视图内移动时视图不动；
        //        仅当光标顶到视图左/右边缘、再继续同向移动时，视图才滚动一根
        //        （左边缘→最右根移出看更早；右边缘→最左根移出看更新）
        const float center_x = state.view().PlotLeft() + state.view().PlotWidth() * 0.5f;
        const KLineSeries* bd = state.view().Data();
        const int   n         = bd ? (int)bd->size() : 0;
        switch (wp) {
            case VK_UP:
                ZoomKeepingCursor(state, center_x, 1.15f);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            case VK_DOWN:
                ZoomKeepingCursor(state, center_x, 1.f / 1.15f);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            case VK_LEFT: {
                if (n <= 0) break;
                int idx = (state.cursor_index >= 0) ? state.cursor_index : state.view().LastVisibleIndex();
                int new_idx = idx - 1;
                if (new_idx < state.view().FirstVisibleIndex())
                    state.view().PanByPixels(state.view().BarWidth());   // 视图左移一根，最右根移出
                new_idx = std::max(0, std::min(new_idx, n - 1));
                state.cursor_index = new_idx;
                indicator_manager::RebuildCost(state);   // 筹码峰跟随光标日期
                state.view().SetCrosshair(state.view().IndexToX((float)new_idx), state.cursor_y);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            case VK_RIGHT: {
                if (n <= 0) break;
                int idx = (state.cursor_index >= 0) ? state.cursor_index : state.view().FirstVisibleIndex();
                int new_idx = idx + 1;
                if (new_idx > state.view().LastVisibleIndex())
                    state.view().PanByPixels(-state.view().BarWidth());  // 视图右移一根，最左根移出
                new_idx = std::max(0, std::min(new_idx, n - 1));
                state.cursor_index = new_idx;
                indicator_manager::RebuildCost(state);   // 筹码峰跟随光标日期
                state.view().SetCrosshair(state.view().IndexToX((float)new_idx), state.cursor_y);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            default:
                break;  // 字母等其它键交给 DefWindowProc（键盘精灵经 WM_CHAR 处理）
        }
        break;
    }

    case WM_MOUSEWHEEL: {
        POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(hwnd, &pt);
        int delta = GET_WHEEL_DELTA_WPARAM(wp);
        float factor = (delta > 0) ? 1.15f : (1.f / 1.15f);
        // Ctrl + 滚轮 = 垂直(价格轴)缩放，锚定光标处价格；普通滚轮 = 水平(时间轴)缩放。
        if (GET_KEYSTATE_WPARAM(wp) & MK_CONTROL) {
            if (!state.sub_rects.empty() &&
                (int)pt.y >= (int)state.sub_rects[0].top) {
                // 光标落在副图区：缩放对应副图 Y 轴
                for (size_t i = 0; i < state.sub_rects.size(); ++i) {
                    const PaneRect& r = state.sub_rects[i];
                    if ((int)pt.y >= (int)r.top && (int)pt.y <= (int)r.bottom) {
                        const float vmin0 = (i + 1 < state.pane_maps.size())
                                                ? state.pane_maps[i + 1].vmin
                                                : 0.f;
                        const float vmax0 = (i + 1 < state.pane_maps.size())
                                                ? state.pane_maps[i + 1].vmax
                                                : 1.f;
                        float nmin = 0.f, nmax = 0.f;
                        VZoomRange(r.top, r.bottom, vmin0, vmax0, (float)pt.y, factor,
                                   nmin, nmax);
                        if ((size_t)i >= state.sub_zoom_min.size()) {
                            state.sub_zoom_min.resize(state.sub_rects.size(), 0.f);
                            state.sub_zoom_max.resize(state.sub_rects.size(), 1.f);
                            state.sub_zoomed.resize(state.sub_rects.size(), 0);
                        }
                        state.sub_zoom_min[i] = nmin;
                        state.sub_zoom_max[i] = nmax;
                        state.sub_zoomed[i]  = 1;
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
            } else if ((int)pt.y >= (int)state.main_pane.top &&
                       (int)pt.y <= (int)state.main_pane.bottom) {
                // 主图区：缩放主图价格轴（Ctrl+滚轮即垂直缩放，不必精确落在右轴条带）
                state.view().VZoomAtPixel((float)pt.y, factor);
                indicator_manager::RebuildCost(state);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            // 不在任何 pane 内：退回普通水平缩放
        }
        ZoomKeepingCursor(state, (float)pt.x, factor);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_LBUTTONDOWN: {
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        // 点到任何地方都先结束输入框编辑：
        // 完整数值保留；半截文本（清空到一半的 "0." / ""）回滚到编辑前的值，
        // 否则"清空重输"的中间值会被下一次操作（如添加均线）固化下来。
        indicator_manager::FinishParamEdit(state);
        if (y < (int)AppState::kTopBand) {                       // 命中顶部工具栏
            const auto tbtns = painter::ComputeToolbar(state, (float)state.client_w);
            for (const auto& b : tbtns) {
                if (x >= (int)b.x0 && x <= (int)b.x1) {
                    if (b.kind == 1) {                          // 复权按钮
                        if (b.disabled) break;                   // 指数：复权无概念，不响应
                        state.adjust_mode = b.id - AppState::kAdjustIdBase;
                        indicator_manager::SwitchSymbol(state, state.data_symbol);   // 重载当前标的应用新复权
                    } else {                                     // 周期按钮：切换数据周期
                        state.period = b.id;
                        state.zoom_base_period = b.id;   // 显式选周期：重置自动聚合基准
                        state.auto_zoomed = false;
                        indicator_manager::ReloadPeriod(state, b.id);
                    }
                    InvalidateRect(hwnd, nullptr, FALSE);
                    break;
                }
            }
            return 0;
        }

        // 主图价格轴（右侧条带）左键上下拖动 → 垂直缩放（任务 #79）
        //   条带 = 右侧 kAxisRight(64px) 价格轴标签区，竖直范围 = 主图 pane。
        //   该区域在筹码面板(CYQ)的右界之外，无论 CYQ 是否开启都不冲突。
        //   命中即进入垂直缩放手势，不再平移（与绘图区内部的左键平移区分开）。
        {
            const float axis_x0 = (float)state.client_w - AppState::kAxisRight;
            const float axis_x1 = (float)state.client_w;
            if (y >= (int)state.main_pane.top && y <= (int)state.main_pane.bottom &&
                x >= (int)axis_x0 && x <= (int)axis_x1) {
                state.vzoom_dragging   = true;
                state.vzoom_start_y    = (float)y;
                state.vzoom_price_min0 = state.view().PriceMin();   // 基准量程（拖拽全程不变）
                state.vzoom_price_max0 = state.view().PriceMax();
                SetCapture(hwnd);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
        }

        // 副图高度拖拽（任务 #82）：在绘图区内、贴近某条 pane 边界的窄带按下 → 进入缩放手势。
        // 分隔条只画在绘图区（x < plot_right），因此与右侧价格轴（垂直缩放）互不冲突。
        // plot_right 随窗口宽度与筹码开关自适应（关筹码时=价格轴左缘，开筹码时减掉筹码面板宽）。
        {
            const float plot_right = state.view().PlotRight();
            if (x < (int)plot_right && !state.sub_rects.empty()) {
                const float sep_hit = 4.f;   // 命中半宽（像素）
                auto try_sep = [&](float sep_y, int idx) {
                    if (state.resizing) return;
                    if (std::fabs((float)y - sep_y) <= sep_hit) {
                        state.resizing     = true;
                        state.resize_index = idx;
                        state.resize_start_y = (float)y;
                        SetCapture(hwnd);
                        InvalidateRect(hwnd, nullptr, FALSE);
                    }
                };
                try_sep(state.sub_rects[0].top, 0);   // 主图 <-> 副图0
                for (size_t k = 1; k < state.sub_rects.size() && !state.resizing; ++k)
                    try_sep(state.sub_rects[k].top, (int)k);   // 副图[k-1] <-> 副图[k]
                if (state.resizing) return 0;
            }
        }

        // 副图（指标副图 + 公式副图）价格轴垂直缩放（任务 #83）：
        // 命中副图右侧 kAxisRight 条带 → 上下拖动缩放该副图 Y 轴（排除主图，主图已在上面处理）。
        {
            const float axis_x0 = (float)state.client_w - AppState::kAxisRight;
            const float axis_x1 = (float)state.client_w;
            if (x >= (int)axis_x0 && x <= (int)axis_x1 && !state.sub_rects.empty()) {
                for (size_t i = 0; i < state.sub_rects.size(); ++i) {
                    const PaneRect& r = state.sub_rects[i];
                    if (y >= (int)r.top && y <= (int)r.bottom) {
                        state.sub_vzoom_dragging = true;
                        state.sub_vzoom_index    = (int)i;
                        state.sub_vzoom_start_y  = (float)y;
                        // 基准量程：优先取已存储的手动量程，否则取当前 pane_maps 显示量程
                        const float vmin0 = ((size_t)i < state.sub_zoom_min.size() && state.sub_zoomed[i])
                                                ? state.sub_zoom_min[i] : state.pane_maps[i + 1].vmin;
                        const float vmax0 = ((size_t)i < state.sub_zoom_max.size() && state.sub_zoomed[i])
                                                ? state.sub_zoom_max[i] : state.pane_maps[i + 1].vmax;
                        state.sub_vzoom_vmin0 = vmin0;
                        state.sub_vzoom_vmax0 = vmax0;
                        SetCapture(hwnd);
                        InvalidateRect(hwnd, nullptr, FALSE);
                        return 0;
                    }
                }
            }
        }

        // 命中参数面板（关闭 / +/-）：优先于图表拖拽
        if (state.param_panel_catalog >= 0) {
            const ParamPanelLayout L = painter::ComputeParamPanel(state);
            if (L.visible) {
                if (x >= (int)L.close_x0 && x <= (int)L.close_x1 &&
                    y >= (int)L.close_y0 && y <= (int)L.close_y1) {
                    // 右上 × 只收起参数面板，绝不删除指标
                    // （删指标请用菜单取消勾选，或在指标线上右键 -> 删除指标）
                    indicator_manager::CloseParamPanel(state);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                // 标题栏拖动把手（避开了关闭按钮）：拖动面板到窗体内任意位置
                if (x >= (int)L.title_x0 && x <= (int)L.title_x1 &&
                    y >= (int)L.title_y0 && y <= (int)L.title_y1) {
                    state.param_panel_moved    = true;
                    state.param_panel_dragging = true;
                    state.param_panel_off_x    = (float)x - L.x0;
                    state.param_panel_off_y    = (float)y - L.y0;
                    state.param_panel_x = L.x0;
                    state.param_panel_y = L.y0;
                    SetCapture(hwnd);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                // 参数控件：按类型分派（复选框直接切换 / 枚举弹候选 / 数值进编辑态）
                for (size_t i = 0; i < L.rows.size(); ++i) {
                    const ParamRowRects& r = L.rows[i];
                    if (x < (int)r.input_x0 || x > (int)r.input_x1) continue;
                    if (y < (int)r.input_y0 || y > (int)r.input_y1) continue;
                    const AppState::ParamRowBinding& binding = state.param_row_bindings[i];
                    if (binding.kind == (int)indicator_catalog::ParamType::Bool) {
                        const indicator_catalog::ParamSet& set =
                            state.indicator_params[(size_t)state.param_panel_catalog];
                        const bool value = !set.slots[(size_t)binding.param_index].flag;
                        indicator_manager::SetSlotBool(state, state.param_panel_catalog,
                                                       binding.param_index, value);
                    } else if (binding.kind == (int)indicator_catalog::ParamType::Enum) {
                        ShowEnumPicker(state, binding.param_index, hwnd);
                    } else {
                        BeginParamEdit(state, (int)i);
                    }
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                // 删除该列表项
                for (size_t i = 0; i < L.rows.size(); ++i) {
                    const ParamRowRects& r = L.rows[i];
                    if (!r.has_del) continue;
                    if (x >= (int)r.del_x0 && x <= (int)r.del_x1 &&
                        y >= (int)r.del_y0 && y <= (int)r.del_y1) {
                        const AppState::ParamRowBinding& binding = state.param_row_bindings[i];
                        indicator_manager::RemoveListItem(state, state.param_panel_catalog,
                                                          binding.param_index, binding.item_index);
                        return 0;
                    }
                }
                // 追加一个列表项
                for (size_t i = 0; i < L.rows.size(); ++i) {
                    const ParamRowRects& r = L.rows[i];
                    if (!r.has_add) continue;
                    if (x >= (int)r.add_x0 && x <= (int)r.add_x1 &&
                        y >= (int)r.add_y0 && y <= (int)r.add_y1) {
                        const AppState::ParamRowBinding& binding = state.param_row_bindings[i];
                        indicator_manager::AddListItem(state, state.param_panel_catalog,
                                                       binding.param_index);
                        return 0;
                    }
                }
                // [−][+] 快速微调
                for (const auto& b : L.buttons) {
                    if (x >= (int)b.x0 && x <= (int)b.x1 &&
                        y >= (int)b.y0 && y <= (int)b.y1) {
                        const AppState::ParamRowBinding& binding = state.param_row_bindings[(size_t)b.pi];
                        indicator_manager::AdjustSlot(state, state.param_panel_catalog,
                                                     binding.param_index, binding.item_index,
                                                     b.action == 1 ? 1 : -1);
                        return 0;
                    }
                }
                if (x >= (int)L.x0 && x <= (int)L.x1 &&
                    y >= (int)L.y0 && y <= (int)L.y1) {
                    return 0;                          // 点面板空白处：不触发图表拖拽
                }
            }
        }

        state.dragging = true;
        state.drag_last_x = x;
        SetCapture(hwnd);
        return 0;
    }

    case WM_LBUTTONUP:
        if (state.param_panel_dragging) {          // 结束面板拖动
            state.param_panel_dragging = false;
            ReleaseCapture();
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        if (state.vzoom_dragging) {                // 结束主图价格轴垂直缩放
            state.vzoom_dragging = false;
            ReleaseCapture();
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        if (state.resizing) {                      // 结束副图高度拖拽
            state.resizing = false;
            ReleaseCapture();
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        if (state.sub_vzoom_dragging) {            // 结束副图 Y 轴垂直缩放
            state.sub_vzoom_dragging = false;
            ReleaseCapture();
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        state.dragging = false;
        ReleaseCapture();
        return 0;

    case WM_LBUTTONDBLCLK: {
        // 双击主图价格轴条带 → 复位为自动量程（取消手动垂直缩放）
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        const float axis_x0 = (float)state.client_w - AppState::kAxisRight;
        const float axis_x1 = (float)state.client_w;
        if (y >= (int)state.main_pane.top && y <= (int)state.main_pane.bottom &&
            x >= (int)axis_x0 && x <= (int)axis_x1) {
            state.view().ResetPriceRange();
            indicator_manager::RebuildCost(state);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        // 双击副图价格轴条带 → 复位该副图为自动量程（任务 #83）
        if (x >= (int)axis_x0 && x <= (int)axis_x1 && !state.sub_rects.empty()) {
            for (size_t i = 0; i < state.sub_rects.size(); ++i) {
                const PaneRect& r = state.sub_rects[i];
                if (y >= (int)r.top && y <= (int)r.bottom) {
                    if (i < state.sub_zoomed.size()) state.sub_zoomed[i] = 0;
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
            }
        }
        break;
    }

    case WM_RBUTTONDOWN:
        state.sel_dragging = true;
        state.sel_start_x = state.sel_cur_x = GET_X_LPARAM(lp);
        state.sel_start_y = state.sel_cur_y = GET_Y_LPARAM(lp);
        SetCapture(hwnd);
        return 0;

    case WM_RBUTTONUP: {
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        if (state.sel_dragging) {
            state.sel_dragging = false;
            const int x1 = state.sel_start_x;
            const int x2 = state.sel_cur_x;
            const int dx_sel = x2 - x1;
            if (dx_sel > 8 || dx_sel < -8) {
                // 右键拖动：框选缩放
                float i0 = state.view().XToIndex((float)((x1 < x2) ? x1 : x2));
                float i1 = state.view().XToIndex((float)((x1 < x2) ? x2 : x1));
                state.view().ZoomToIndexRange(i0, i1);
                indicator_manager::RebuildCost(state);   // 框选缩放 → 重采样筹码
                ReleaseCapture();
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            // 右键短按（未拖动）视为点击：弹出指标上下文菜单
            ReleaseCapture();
            const int catalog = painter::HitTestIndicator(state, (float)x, (float)y);
            state.context_catalog = catalog;
            app_menu::ShowIndicatorContextMenu(state, hwnd, catalog, x, y);
            return 0;
        }
        ReleaseCapture();
        return 0;
    }

    case WM_MOUSEMOVE: {
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        if (state.param_panel_dragging) {
            // 拖动参数面板：跟随鼠标，随后由 ComputeParamPanel 夹在窗体内
            state.param_panel_x = (float)x - state.param_panel_off_x;
            state.param_panel_y = (float)y - state.param_panel_off_y;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        if (state.resizing) {
            // 副图高度拖拽（任务 #82）：把光标的 Y 当作分隔条新位置，重算布局。
            const float gap    = 4.f;
            const float usable = (float)state.client_h - AppState::kAxisBottom;
            if (state.resize_index == 0) {
                // 主图 <-> 副图0：调整主图占比（其余副图等比缩放）
                const float min_main = 80.f;
                const float min_sub_total = 60.f;
                float new_main_bottom = (float)y - gap;   // sub_rects[0].top = main_bottom + gap
                new_main_bottom = std::clamp(new_main_bottom,
                                            AppState::kTopBand + min_main,
                                            usable - min_sub_total);
                state.main_split = (new_main_bottom - AppState::kTopBand) / usable;
                state.main_split_set = true;
            } else {
                // 副图[k-1] <-> 副图[k]：只在两格之间重分配高度，其余副图不动。
                // 权重和=1 不变：把两格权重和保持为它们原来的占比，仅改分配比例。
                const int k = state.resize_index;
                const PaneRect& above = state.sub_rects[(size_t)k - 1];
                const PaneRect& below = state.sub_rects[(size_t)k];
                const float min_h = 24.f;
                const float yy = std::clamp((float)y, above.top + min_h, below.bottom - min_h);
                const float sub_total = usable - state.main_pane.bottom - gap * (float)state.sub_rects.size();
                const float unit = sub_total > 1e-6f ? sub_total : 1.f;   // 权重=像素高度/unit
                const float old_sum_px = (above.bottom - above.top) + (below.bottom - below.top);
                const float sum_w = old_sum_px / unit;                    // 两格权重和（不变）
                const float new_w_above = (yy - above.top) / unit;
                state.sub_weights[(size_t)k - 1] = new_w_above;
                state.sub_weights[(size_t)k]     = sum_w - new_w_above;
            }
            indicator_manager::LayoutPanes(state, state.client_w, state.client_h);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        if (state.sub_vzoom_dragging) {
            // 副图 Y 轴垂直缩放（任务 #83）：上拖放大、下拖缩小，锚定拖拽起点处数值。
            const int i = state.sub_vzoom_index;
            const PaneRect& r = state.sub_rects[(size_t)i];
            const float dy     = (float)y - state.sub_vzoom_start_y;
            const float factor = expf(-dy * 0.012f);    // 每像素 ~1.2% 缩放
            float new_min = 0.f, new_max = 0.f;
            VZoomRange(r.top, r.bottom, state.sub_vzoom_vmin0, state.sub_vzoom_vmax0,
                       state.sub_vzoom_start_y, factor, new_min, new_max);
            if ((size_t)i >= state.sub_zoom_min.size()) {
                state.sub_zoom_min.resize(state.sub_rects.size(), 0.f);
                state.sub_zoom_max.resize(state.sub_rects.size(), 1.f);
                state.sub_zoomed.resize(state.sub_rects.size(), 0);
            }
            state.sub_zoom_min[(size_t)i] = new_min;
            state.sub_zoom_max[(size_t)i] = new_max;
            state.sub_zoomed[(size_t)i]  = 1;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        if (state.vzoom_dragging) {
            // 垂直缩放主图价格轴：上拖(dy<0)放大（量程变窄），下拖缩小。
            // 以拖拽起点处的价格为锚点（绝对从基准量程计算，无累积漂移）：
            // 锚点价格在新量程里始终落在起点 Y，符合"抓哪点哪不动"的直觉。
            const float dy     = (float)y - state.vzoom_start_y;
            const float factor = expf(-dy * 0.012f);   // 每像素 ~1.2% 缩放
            ChartView& view = state.view();
            const float h      = view.PlotHeight() > 1e-6f ? view.PlotHeight() : 1e-6f;
            float f = (state.vzoom_start_y - view.PlotTop()) / h;
            f = std::clamp(f, 0.f, 1.f);
            const float lo0    = state.vzoom_price_min0;
            const float hi0    = state.vzoom_price_max0;
            const float range0 = hi0 - lo0;
            const float anchor = hi0 - f * range0;     // = YToPrice(start_y) 反推
            const float newRange = range0 / factor;
            view.SetPriceRange(anchor - (1.f - f) * newRange,
                               anchor + f * newRange);
            indicator_manager::RebuildCost(state);   // 价格轴变了 → 重采样筹码
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        if (state.sel_dragging) {
            state.sel_cur_x = x;
            state.sel_cur_y = y;
        } else if (state.dragging) {
            const int dx = x - state.drag_last_x;
            state.drag_last_x = x;
            state.view().PanByPixels((float)dx);
            indicator_manager::RebuildCost(state);   // 平移改变可见价格轴 → 重采样筹码
        } else if (y >= (int)AppState::kTopBand) {
            state.view().SetCrosshair((float)x, (float)y);
            // 同步键盘光标位置（数据索引 + 纵向像素）
            const KLineSeries* bd = state.view().Data();
            const int n = bd ? (int)bd->size() : 0;
            if (n > 0) {
                state.cursor_index = std::max(0, std::min(n - 1,
                    (int)std::lround(state.view().XToIndex((float)x))));
                state.cursor_y = (float)y;
                indicator_manager::RebuildCost(state);   // 筹码峰跟随光标日期（内部有 as_of 缓存）
            }
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_SETCURSOR: {
        // 鼠标悬停在右侧价格轴条带（主图或副图）上方时，显示竖向缩放光标，
        // 提示「这里可以上下拖动做垂直缩放」（普通箭头则代表平移/十字光标）。
        POINT pt; GetCursorPos(&pt); ScreenToClient(hwnd, &pt);
        const float ax0 = (float)state.client_w - AppState::kAxisRight;
        const float ax1 = (float)state.client_w;
        const bool over_axis = (pt.x >= (int)ax0 && pt.x <= (int)ax1);
        bool in_pane = ((int)pt.y >= (int)state.main_pane.top &&
                        (int)pt.y <= (int)state.main_pane.bottom);
        if (!in_pane && !state.sub_rects.empty()) {
            for (size_t i = 0; i < state.sub_rects.size(); ++i) {
                const PaneRect& r = state.sub_rects[i];
                if ((int)pt.y >= (int)r.top && (int)pt.y <= (int)r.bottom) {
                    in_pane = true;
                    break;
                }
            }
        }
        if (over_axis && in_pane) {
            SetCursor(LoadCursor(nullptr, IDC_SIZENS));
            return TRUE;          // 已处理，阻止 DefWindowProc 复位成箭头
        }
        break;                    // 交给 DefWindowProc（默认箭头）
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        state.renderer().Begin();
        painter::DrawChart(state);
        state.renderer().End();
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_COMMAND: {
        const int id = (int)LOWORD(wp);
        if (id >= AppState::kIdIndicatorBase &&
            id < AppState::kIdIndicatorBase + indicator_catalog::Count()) {
            // 指标菜单：已显示的再点一次即取消显示（勾选状态自动同步）
            const int catalog = id - AppState::kIdIndicatorBase;
            const bool was_active = indicator_manager::IsActive(state, catalog);
            indicator_manager::ToggleIndicator(state, catalog);
            // 点菜单即打开该指标的参数面板（对齐参考前端"添加 XX"）
            if (!was_active && state.param_panel_catalog != catalog) {
                state.param_panel_catalog = catalog;
                state.param_panel_moved = false;      // 用默认位置
            }
            InvalidateRect(hwnd, nullptr, FALSE);
        } else if (id == AppState::kIdReloadData) {
            // 菜单【数据】→【通达信数据源】：
            //   1) 让用户选择本地通达信安装目录（含 vipdoc）；
            //   2) 未选择 / 无效 → 沿用当前或默认探测路径；
            //   3) 仍无数据 → 回退 exe 同目录 data\sh000001_daily.csv。
            std::wstring picked;
            if (plat::PickFolder(picked, L"选择通达信安装目录（应为包含 vipdoc 的目录）")) {
                const std::string dir = plat::WideToUtf8(picked);
                std::string resolved;
                if (tdx_day::ResolveVipdocRoot(dir, resolved)) {
                    state.vipdoc_root = resolved;
                } else {
                    MessageBoxW(hwnd,
                                L"所选目录不是有效的通达信数据目录\n（需包含 sh/sz/bj 下的 lday）",
                                L"通达信数据源", MB_ICONWARNING);
                }
            }
            if (state.vipdoc_root.empty()) {
                std::string root;
                if (tdx_day::DetectVipdocRoot(root)) state.vipdoc_root = root;   // 默认路径
            }

            if (!state.vipdoc_root.empty() && !state.data_symbol.empty()) {
                indicator_manager::SwitchSymbol(state, state.data_symbol);   // 含复权 + 重算 + 重排
            } else {
                // 无通达信数据：回退 CSV 兜底（优先 database\，兼容旧 data\）
                std::string csvPath = AppState::GetExeDir() + "\\database\\sh000001_daily.csv";
                if (GetFileAttributesA(csvPath.c_str()) == INVALID_FILE_ATTRIBUTES)
                    csvPath = AppState::GetExeDir() + "\\data\\sh000001_daily.csv";
                KLineSeries bars;
                if (LoadBaostockCsv(csvPath, bars)) {
                    state.PublishMarketData(std::move(bars));
                    indicator_manager::UpdateIndicators(state);
                    indicator_manager::PrepareView(state);
                    indicator_manager::RebuildCost(state);
                    indicator_manager::UpdateWindowTitle(state);
                    InvalidateRect(hwnd, nullptr, FALSE);
                } else {
                    MessageBoxW(hwnd,
                                L"未找到可用数据（通达信目录为空，且缺少 data\\sh000001_daily.csv）",
                                L"通达信数据源", MB_ICONWARNING);
                }
            }
        } else if (id == AppState::kIdModifyParam) {
            // 右键菜单：修改指标参数（聚焦该指标的参数面板）
            if (state.context_catalog == AppState::kHitFormula) {
                // 用户公式副图：打开公式编辑器直接改公式（改完即保存并重新应用）
                formula_manager::EditCurrentFormula(hwnd, &state);
                InvalidateRect(hwnd, nullptr, FALSE);
            } else if (state.context_catalog >= 0) {
                indicator_manager::ActivateIndicator(state, state.context_catalog);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
        } else if (id == AppState::kIdDeleteIndicator) {
            // 右键菜单：删除指标
            if (state.context_catalog == AppState::kHitFormula) {
                // 用户公式副图：从图上移除（公式文件保留）
                formula_manager::RemoveCurrentFormula(&state);
                InvalidateRect(hwnd, nullptr, FALSE);
            } else if (state.context_catalog >= 0) {
                indicator_manager::DeactivateIndicator(state, state.context_catalog);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
        } else if (id == AppState::kIdFormulaManager) {
            formula_manager::RunFormulaManager(hwnd, &state);
            InvalidateRect(hwnd, nullptr, FALSE);
        } else if (id == AppState::kIdExportPng) {
            // 直接写 std::wstring(a.begin(), b.end()) 会让 begin/end 指向两个不同的临时对象。
            const std::wstring dir = Utf8ToWide(AppState::GetExeDir());
            const std::wstring png = dir + L"\\export.png";
            const int rc = painter::DumpFrame(state, png);
            InvalidateRect(hwnd, nullptr, FALSE);      // 离屏渲染期间换过渲染器，重绘窗口
            if (rc != 0) {
                MessageBoxW(hwnd, (L"导出 PNG 失败，路径：" + png).c_str(),
                            L"数据", MB_ICONWARNING);
            }
        }
        return 0;
    }

    case WM_DESTROY:
        capital_store::FlushIfDirty();   // 股本库若还有脏数据，退前落盘
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

// 平台无关事件入口（P2 迁移期）：从 Event 取原始消息复用既有逻辑。
// 待 macOS 后端接入后，再逐步改为按 e.type / 归一化字段分发。
intptr_t HandleEvent(const plat::Event& e) {
    return (intptr_t)HandleMessage(static_cast<HWND>(e.native_hwnd), e.raw_msg, e.raw_wp, e.raw_lp);
}

// 菜单命令入口（macOS 的 NSMenu 直接投递 id；Windows 走 WM_COMMAND）。
// Windows 构建下合成一条 WM_COMMAND 复用既有分发，保持单一实现。
void HandleMenuCommand(int id) {
    AppState& state = AppState::Get();
    HandleMessage(static_cast<HWND>(state.hwnd), WM_COMMAND, (WPARAM)(id & 0xFFFF), 0);
}

} // namespace input_controller
