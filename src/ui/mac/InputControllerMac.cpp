#include "InputController.h"

#include "AppState.h"
#include "AppMenu.h"
#include "CapitalStore.h"
#include "FormulaManager.h"
#include "IndicatorManager.h"
#include "KeyboardWizard.h"
#include "features/BacktestController.h"   // 切周期/复权后回测编排
#include "kline_agg.h"
#include "LocalDataLoader.h"
#include "Painter.h"
#include "TdxDayLoader.h"
#include "platform/IWindow.h"
#include "platform/fs_util.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cwctype>

namespace input_controller {
namespace {
void VZoomRange(float top, float bottom, float vmin, float vmax,
                float y_anchor, float factor, float& out_min, float& out_max) {
    float range = vmax - vmin;
    if (range <= 0.f) range = 1.f;
    const float h = (bottom - top) > 1e-6f ? (bottom - top) : 1e-6f;
    float f = (y_anchor - top) / h;
    f = std::clamp(f, 0.f, 1.f);
    const float anchor = vmax - f * range;
    const float new_range = range / factor;
    out_min = anchor - (1.f - f) * new_range;
    out_max = anchor + f * new_range;
}

// 统一走「请求重绘」：真正绘制由视图在 drawRect 时执行（与 Windows 的 WM_PAINT 同构），
// 连续输入/鼠标移动只会合并成一次绘制。
void Render(AppState& state) {
    if (state.hwnd) plat::RequestRepaint(state.hwnd);
}

void BeginParamEdit(AppState& state, int row) {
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
        state.param_edit_text.clear();
        state.param_edit_prev_num = slot.num;
        state.param_edit_any = false;
        state.param_edit_digit = false;
    } else if (binding.kind == (int)indicator_catalog::ParamType::PeriodList) {
        if (binding.item_index < 0 || binding.item_index >= (int)slot.list.size()) return;
        state.param_edit_catalog = catalog;
        state.param_edit_row = row;
        state.param_edit_text.clear();
        state.param_edit_prev_item = slot.list[(size_t)binding.item_index];
        state.param_edit_any = false;
        state.param_edit_digit = false;
    }
}

void ApplyParamEditText(AppState& state) {
    const int catalog = state.param_edit_catalog;
    const int row = state.param_edit_row;
    if (catalog < 0 || row < 0) return;
    if (row >= (int)state.param_row_bindings.size()) return;
    if (state.param_edit_text.empty()) return;
    const AppState::ParamRowBinding& binding = state.param_row_bindings[(size_t)row];
    indicator_manager::SetSlotFromText(state, catalog, binding.param_index,
                                       binding.item_index, state.param_edit_text);
}

void CommitParamEdit(AppState& state) {
    ApplyParamEditText(state);
    indicator_manager::ResetParamEdit(state);
}

void OpenDataFolder(AppState& state) {
    std::wstring picked;
    if (plat::PickFolder(picked, L"选择通达信安装目录（应为包含 vipdoc 的目录）")) {
        const std::string dir = plat::WideToUtf8(picked);
        std::string resolved;
        if (tdx_day::ResolveVipdocRoot(dir, resolved)) {
            state.vipdoc_root = resolved;
        } else {
            plat::ShowAlert(L"通达信数据源",
                            L"所选目录不是有效的通达信数据目录\n（需包含 sh/sz/bj 下的 lday）");
        }
    }
    if (state.vipdoc_root.empty()) {
        std::string root;
        if (tdx_day::DetectVipdocRoot(root)) state.vipdoc_root = root;
    }

    if (!state.vipdoc_root.empty() && !state.data_symbol.empty()) {
        indicator_manager::SwitchSymbol(state, state.data_symbol);
    } else {
        std::string csv = AppState::GetDataDir() + "/sh000001_daily.csv";
        if (!plat::FileExists(csv)) csv = AppState::GetExeDir() + "/data/sh000001_daily.csv";
        KLineSeries bars;
        if (LoadBaostockCsv(csv, bars)) {
            state.daily_bars = bars;   // CSV 同样是日线；周/月/季/年需要它做聚合
            kline_agg::Period p;
            KLineSeries shown = kline_agg::PeriodOfIndex(state.period, p)
                                    ? kline_agg::Aggregate(bars, p) : bars;
            state.PublishMarketData(std::move(shown));
            indicator_manager::UpdateIndicators(state);
            indicator_manager::PrepareView(state);
            indicator_manager::RebuildCost(state);
            indicator_manager::UpdateWindowTitle(state);
        } else {
            plat::ShowAlert(L"通达信数据源",
                            L"未找到可用数据（通达信目录为空，且缺少 data/sh000001_daily.csv）");
        }
    }
}

void ShowEnumPicker(AppState& state, int param_index) {
    const int catalog = state.param_panel_catalog;
    if (catalog < 0 || param_index < 0) return;
    const auto& schema = indicator_catalog::ParamSchema(catalog);
    if ((size_t)param_index >= schema.size()) return;
    const auto& spec = schema[(size_t)param_index];
    if (spec.type != indicator_catalog::ParamType::Enum || spec.enum_opts.empty()) return;

    int choice = -1;
    if (plat::PickChoice(L"选择参数值", spec.enum_opts, choice) &&
        choice >= 0 && choice < (int)spec.enum_opts.size()) {
        indicator_manager::SetSlotEnum(state, catalog, param_index, spec.enum_opts[(size_t)choice]);
    }
}

void HandleToolbarClick(AppState& state, int x) {
    const auto buttons = painter::ComputeToolbar(state, (float)state.client_w);
    for (const auto& b : buttons) {
        if (x < (int)b.x0 || x > (int)b.x1) continue;
        if (b.disabled) return;
        if (b.kind == 1) {
            state.adjust_mode = b.id - AppState::kAdjustIdBase;
            indicator_manager::SwitchSymbol(state, state.data_symbol);
            // 切回不复权 → 清理；切到前/后复权且启用过 → 用同样参数重跑
            backtest_controller::OnSymbolChanged(state);
        } else {
            state.period = b.id;
            state.zoom_base_period = b.id;
            state.auto_zoomed = false;
            indicator_manager::ReloadPeriod(state, b.id);
            // 周期变了 bars 也变：启用过回测则按新周期重跑
            backtest_controller::OnSymbolChanged(state);
        }
        Render(state);
        return;
    }
}

bool HandleParamPanelClick(AppState& state, int x, int y) {
    if (state.param_panel_catalog < 0) return false;
    const auto layout = painter::ComputeParamPanel(state);
    if (!layout.visible) return false;

    if (x >= (int)layout.close_x0 && x <= (int)layout.close_x1 &&
        y >= (int)layout.close_y0 && y <= (int)layout.close_y1) {
        indicator_manager::CloseParamPanel(state);
        Render(state);
        return true;
    }
    if (x >= (int)layout.title_x0 && x <= (int)layout.title_x1 &&
        y >= (int)layout.title_y0 && y <= (int)layout.title_y1) {
        state.param_panel_moved = true;
        state.param_panel_dragging = true;
        state.param_panel_off_x = (float)x - layout.x0;
        state.param_panel_off_y = (float)y - layout.y0;
        state.param_panel_x = layout.x0;
        state.param_panel_y = layout.y0;
        return true;
    }
    for (size_t i = 0; i < layout.rows.size(); ++i) {
        const auto& r = layout.rows[i];
        if (x < (int)r.input_x0 || x > (int)r.input_x1 ||
            y < (int)r.input_y0 || y > (int)r.input_y1) continue;
        const auto& binding = state.param_row_bindings[i];
        if (binding.kind == (int)indicator_catalog::ParamType::Bool) {
            const auto& set = state.indicator_params[(size_t)state.param_panel_catalog];
            const bool value = !set.slots[(size_t)binding.param_index].flag;
            indicator_manager::SetSlotBool(state, state.param_panel_catalog,
                                           binding.param_index, value);
        } else if (binding.kind == (int)indicator_catalog::ParamType::Enum) {
            ShowEnumPicker(state, binding.param_index);
        } else {
            BeginParamEdit(state, (int)i);
        }
        Render(state);
        return true;
    }
    // 列表项删除（Windows WM_LBUTTONDOWN 中的 has_del 分支）
    for (size_t i = 0; i < layout.rows.size(); ++i) {
        const auto& r = layout.rows[i];
        if (!r.has_del) continue;
        if (x >= (int)r.del_x0 && x <= (int)r.del_x1 &&
            y >= (int)r.del_y0 && y <= (int)r.del_y1) {
            const auto& binding = state.param_row_bindings[i];
            indicator_manager::RemoveListItem(state, state.param_panel_catalog,
                                              binding.param_index, binding.item_index);
            return true;
        }
    }
    // 列表项追加（Windows has_add 分支）
    for (size_t i = 0; i < layout.rows.size(); ++i) {
        const auto& r = layout.rows[i];
        if (!r.has_add) continue;
        if (x >= (int)r.add_x0 && x <= (int)r.add_x1 &&
            y >= (int)r.add_y0 && y <= (int)r.add_y1) {
            const auto& binding = state.param_row_bindings[i];
            indicator_manager::AddListItem(state, state.param_panel_catalog, binding.param_index);
            return true;
        }
    }
    for (const auto& b : layout.buttons) {
        if (x >= (int)b.x0 && x <= (int)b.x1 &&
            y >= (int)b.y0 && y <= (int)b.y1) {
            const auto& binding = state.param_row_bindings[(size_t)b.pi];
            indicator_manager::AdjustSlot(state, state.param_panel_catalog,
                                         binding.param_index, binding.item_index,
                                         b.action == 1 ? 1 : -1);
            Render(state);
            return true;
        }
    }
    if (x >= (int)layout.x0 && x <= (int)layout.x1 &&
        y >= (int)layout.y0 && y <= (int)layout.y1) return true;
    return false;
}

} // namespace

void ZoomKeepingCursor(AppState& state, float factor) {
    ChartView& view = state.view();
    float anchor_x = view.PlotLeft() + view.PlotWidth() * 0.5f;
    if (state.cursor_index >= view.FirstVisibleIndex() &&
        state.cursor_index <= view.LastVisibleIndex()) {
        anchor_x = view.IndexToX((float)state.cursor_index);
    }
    view.ZoomAtPixel(anchor_x, factor);
    if (state.cursor_index >= 0) {
        view.SetCrosshair(view.IndexToX((float)state.cursor_index), state.cursor_y);
    }
    indicator_manager::RebuildCost(state);
    indicator_manager::UpdateAutoLevel(state, factor < 1.f);
}

void HandleMenuCommand(int id) {
    AppState& state = AppState::Get();

    if (id >= AppState::kIdIndicatorBase &&
        id < AppState::kIdIndicatorBase + indicator_catalog::Count()) {
        const int catalog = id - AppState::kIdIndicatorBase;
        indicator_manager::ToggleIndicator(state, catalog);
        // 指标首次显示不再自动弹出参数面板；需要调整时走右键「修改指标参数」
        Render(state);
        return;
    }

    switch (id) {
    case AppState::kIdReloadData:
        OpenDataFolder(state);
        Render(state);
        break;
    case AppState::kIdExportPng: {
        const std::wstring png = plat::Utf8ToWide(AppState::GetExeDir()) + L"/export.png";
        const int rc = painter::DumpFrame(state, png);
        Render(state);
        if (rc != 0) plat::ShowAlert(L"数据", L"导出 PNG 失败：" + png);
        break;
    }
    case AppState::kIdModifyParam:
        if (state.context_catalog == AppState::kHitFormula) {
            formula_manager::EditCurrentFormula(state.hwnd, &state);
        } else if (state.context_catalog >= 0) {
            indicator_manager::ActivateIndicator(state, state.context_catalog);
        }
        Render(state);
        break;
    case AppState::kIdDeleteIndicator:
        if (state.context_catalog == AppState::kHitFormula) {
            formula_manager::RemoveCurrentFormula(&state);
        } else if (state.context_catalog >= 0) {
            indicator_manager::DeactivateIndicator(state, state.context_catalog);
        }
        Render(state);
        break;
    case AppState::kIdFormulaManager:
        formula_manager::RunFormulaManager(state.hwnd, &state);
        Render(state);
        break;
    case AppState::kIdBacktestVolumeMode:
        if (app_menu::RunBacktestVolumeDialog(state)) Render(state);
        break;
    case AppState::kIdBacktestVolumeSideways:
        plat::ShowAlert(L"策略回测", L"倍量横盘尚未实现。");
        break;
    default:
        break;
    }
}

intptr_t HandleEvent(const plat::Event& e) {
    AppState& state = AppState::Get();

    switch (e.type) {
    case plat::Event::Resize: {
        state.client_w = e.x;
        state.client_h = e.y;
        state.renderer().Resize((plat::u32)state.client_w, (plat::u32)state.client_h);
        if (state.client_w > 0 && state.client_h > 0) {
            const float old_plot_w = state.view().PlotWidth();
            const float old_bar_w = state.view().BarWidth();
            const float right_anchor = state.view().XToIndex(state.view().PlotRight());
            const int visible = (old_bar_w > 1e-6f && old_plot_w > 1e-6f)
                                    ? std::max(1, (int)std::round(old_plot_w / old_bar_w)) : 0;
            state.view().SetViewport(state.client_w, state.client_h);
            indicator_manager::LayoutPanes(state, state.client_w, state.client_h);
            if (visible > 0) state.view().Reflow(visible, right_anchor);
            state.view().RecalcPriceRange();
            Render(state);
        }
        return 0;
    }

    case plat::Event::Char: {
        if (state.param_edit_row >= 0) {
            const wchar_t ch = (wchar_t)e.key;
            if (ch == L'\b') {
                if (!state.param_edit_text.empty()) {
                    state.param_edit_any = true;
                    state.param_edit_text.pop_back();
                    ApplyParamEditText(state);
                }
            } else if (std::iswdigit((wint_t)ch) || ch == L'.') {
                if (!state.param_edit_any) state.param_edit_text.clear();
                state.param_edit_any = true;
                if (std::iswdigit((wint_t)ch)) state.param_edit_digit = true;
                state.param_edit_text.push_back(ch);
                ApplyParamEditText(state);
            }
            Render(state);
            return 0;
        }
        keyboard_wizard::HandleCommandChar(state, (wchar_t)e.key);
        Render(state);
        return 0;
    }

    case plat::Event::KeyDown: {
        if (state.param_edit_row >= 0) {
            if (e.key == 36) { CommitParamEdit(state); Render(state); return 0; }
            if (e.key == 53) {
                if (state.param_edit_any) indicator_manager::RevertParamEdit(state);
                else indicator_manager::CloseParamPanel(state);
                Render(state);
                return 0;
            }
            // 与 Windows 的 `break`（跳出 switch）等价：输入框编辑时其余按键一律不处理，
            // 否则方向键会穿透到下面的视图态，导致"输入参数时按方向键图被缩放"。
            return 0;
        }

        if (state.palette_active) {
            if (e.key == 125) {
                if (state.palette_sel + 1 < (int)state.palette_matches.size()) ++state.palette_sel;
                Render(state);
                return 0;
            }
            if (e.key == 126) {
                if (state.palette_sel > 0) --state.palette_sel;
                Render(state);
                return 0;
            }
            if (e.key == 53) {
                keyboard_wizard::PaletteClose(state);
                Render(state);
                return 0;
            }
        }

        if (e.key == 53 && state.param_panel_catalog >= 0) {
            indicator_manager::CloseParamPanel(state);
            Render(state);
            return 0;
        }

        const KLineSeries* bars = state.view().Data();
        const int n = bars ? (int)bars->size() : 0;
        if (e.key == 126) { ZoomKeepingCursor(state, 1.15f); Render(state); return 0; }
        if (e.key == 125) { ZoomKeepingCursor(state, 1.f / 1.15f); Render(state); return 0; }
        if ((e.key == 123 || e.key == 124) && n > 0) {
            // 无光标时的起点与 Windows 一致：← 从最右可见根开始，→ 从最左可见根开始
            const int step = (e.key == 123) ? -1 : 1;
            const int idx = (state.cursor_index >= 0)
                                ? state.cursor_index
                                : ((step < 0) ? state.view().LastVisibleIndex()
                                              : state.view().FirstVisibleIndex());
            int new_idx = idx + step;
            if (new_idx < state.view().FirstVisibleIndex())
                state.view().PanByPixels(state.view().BarWidth());
            if (new_idx > state.view().LastVisibleIndex())
                state.view().PanByPixels(-state.view().BarWidth());
            new_idx = std::max(0, std::min(new_idx, n - 1));
            state.cursor_index = new_idx;
            indicator_manager::RebuildCost(state);
            state.view().SetCrosshair(state.view().IndexToX((float)new_idx), state.cursor_y);
            Render(state);
            return 0;
        }
        return 0;
    }

    case plat::Event::MouseWheel: {
        // e.wheel 是「滚轮格数」（鼠标一格 = 1；触控板已按像素归一化）。
        // 用 pow 连续缩放：触控板的多事件滑动变平滑，鼠标一格仍是 15%（与 Windows 一致）。
        const float factor = std::pow(1.15f, e.wheel);
        if (e.ctrl) {
            if (!state.sub_rects.empty() && e.y >= (int)state.sub_rects[0].top) {
                for (size_t i = 0; i < state.sub_rects.size(); ++i) {
                    const PaneRect& r = state.sub_rects[i];
                    if (e.y < (int)r.top || e.y > (int)r.bottom) continue;
                    const float vmin0 = (i + 1 < state.pane_maps.size()) ? state.pane_maps[i + 1].vmin : 0.f;
                    const float vmax0 = (i + 1 < state.pane_maps.size()) ? state.pane_maps[i + 1].vmax : 1.f;
                    float nmin = 0.f, nmax = 0.f;
                    VZoomRange(r.top, r.bottom, vmin0, vmax0, (float)e.y, factor, nmin, nmax);
                    if (i >= state.sub_zoom_min.size()) {
                        state.sub_zoom_min.resize(state.sub_rects.size(), 0.f);
                        state.sub_zoom_max.resize(state.sub_rects.size(), 1.f);
                        state.sub_zoomed.resize(state.sub_rects.size(), 0);
                    }
                    state.sub_zoom_min[i] = nmin;
                    state.sub_zoom_max[i] = nmax;
                    state.sub_zoomed[i] = 1;
                    Render(state);
                    return 0;
                }
            } else if (e.y >= (int)state.main_pane.top && e.y <= (int)state.main_pane.bottom) {
                state.view().VZoomAtPixel((float)e.y, factor);
                indicator_manager::RebuildCost(state);
                Render(state);
                return 0;
            }
        }
        ChartView& view = state.view();
        float anchor_x = (float)e.x;
        if (state.cursor_index >= view.FirstVisibleIndex() &&
            state.cursor_index <= view.LastVisibleIndex()) {
            anchor_x = view.IndexToX((float)state.cursor_index);
        }
        view.ZoomAtPixel(anchor_x, factor);
        indicator_manager::RebuildCost(state);
        indicator_manager::UpdateAutoLevel(state, factor < 1.f);
        Render(state);
        return 0;
    }

    case plat::Event::MouseDown: {
        if (e.button == 1) {
            // 逐行对应 Windows WM_RBUTTONDOWN
            state.sel_dragging = true;
            state.sel_start_x = state.sel_cur_x = e.x;
            state.sel_start_y = state.sel_cur_y = e.y;
            return 0;
        }
        indicator_manager::FinishParamEdit(state);
        if (e.y < (int)AppState::kTopBand) {
            HandleToolbarClick(state, e.x);
            return 0;
        }

        const float axis_x0 = (float)state.client_w - AppState::kAxisRight;
        if (e.y >= (int)state.main_pane.top && e.y <= (int)state.main_pane.bottom &&
            e.x >= (int)axis_x0) {
            state.vzoom_dragging = true;
            state.vzoom_start_y = (float)e.y;
            state.vzoom_price_min0 = state.view().PriceMin();
            state.vzoom_price_max0 = state.view().PriceMax();
            return 0;
        }

        // 副图分隔条：贴近 pane 边界的窄带按下 → 拖拽改变高度（对应 Windows 任务 #82）
        const float plot_right = state.view().PlotRight();
        if (e.x < (int)plot_right && !state.sub_rects.empty()) {
            const float sep_hit = 4.f;
            auto try_sep = [&](float sep_y, int idx) {
                if (state.resizing) return;
                if (std::fabs((float)e.y - sep_y) <= sep_hit) {
                    state.resizing = true;
                    state.resize_index = idx;
                    state.resize_start_y = (float)e.y;
                }
            };
            try_sep(state.sub_rects[0].top, 0);
            for (size_t k = 1; k < state.sub_rects.size() && !state.resizing; ++k)
                try_sep(state.sub_rects[k].top, (int)k);
            if (state.resizing) return 0;
        }

        // 副图右侧价格轴条带：拖拽缩放该副图 Y 轴（Windows 任务 #83）
        if (e.x >= (int)axis_x0 && !state.sub_rects.empty()) {
            for (size_t i = 0; i < state.sub_rects.size(); ++i) {
                const PaneRect& r = state.sub_rects[i];
                if (e.y < (int)r.top || e.y > (int)r.bottom) continue;
                state.sub_vzoom_dragging = true;
                state.sub_vzoom_index = (int)i;
                state.sub_vzoom_start_y = (float)e.y;
                const float vmin0 = (i < state.sub_zoom_min.size() && state.sub_zoomed[i])
                                        ? state.sub_zoom_min[i] : state.pane_maps[i + 1].vmin;
                const float vmax0 = (i < state.sub_zoom_max.size() && state.sub_zoomed[i])
                                        ? state.sub_zoom_max[i] : state.pane_maps[i + 1].vmax;
                state.sub_vzoom_vmin0 = vmin0;
                state.sub_vzoom_vmax0 = vmax0;
                return 0;
            }
        }

        if (HandleParamPanelClick(state, e.x, e.y)) return 0;

        state.dragging = true;
        state.drag_last_x = e.x;
        return 0;
    }

    case plat::Event::MouseUp: {
        if (e.button == 1) {
            // 逐行对应 Windows WM_RBUTTONUP：只有 sel_dragging 为真才处理
            if (!state.sel_dragging) return 0;
            state.sel_dragging = false;
            const int x1 = state.sel_start_x;
            const int x2 = state.sel_cur_x;
            const int dx_sel = x2 - x1;
            if (dx_sel > 8 || dx_sel < -8) {
                // 右键拖动：框选缩放
                const float i0 = state.view().XToIndex((float)((x1 < x2) ? x1 : x2));
                const float i1 = state.view().XToIndex((float)((x1 < x2) ? x2 : x1));
                state.view().ZoomToIndexRange(i0, i1);
                indicator_manager::RebuildCost(state);
                Render(state);
                return 0;
            }
            // 右键短按：命中指标后弹出上下文菜单
            const int catalog = painter::HitTestIndicator(state, (float)e.x, (float)e.y);
            state.context_catalog = catalog;
            app_menu::ShowIndicatorContextMenu(state, state.hwnd, catalog, e.x, e.y);
            return 0;
        }
        state.param_panel_dragging = false;
        state.vzoom_dragging = false;
        state.resizing = false;
        state.sub_vzoom_dragging = false;
        state.dragging = false;
        state.sel_dragging = false;
        Render(state);
        return 0;
    }

    case plat::Event::MouseDblClk: {
        const float axis_x0 = (float)state.client_w - AppState::kAxisRight;
        if (e.y >= (int)state.main_pane.top && e.y <= (int)state.main_pane.bottom &&
            e.x >= (int)axis_x0) {
            state.view().ResetPriceRange();
            indicator_manager::RebuildCost(state);
            Render(state);
            return 0;
        }
        // 双击副图价格轴 → 取消该副图的手动量程（Windows 任务 #83）
        if (e.x >= (int)axis_x0) {
            for (size_t i = 0; i < state.sub_rects.size(); ++i) {
                const PaneRect& r = state.sub_rects[i];
                if (e.y >= (int)r.top && e.y <= (int)r.bottom) {
                    if (i < state.sub_zoomed.size()) state.sub_zoomed[i] = 0;
                    Render(state);
                    return 0;
                }
            }
        }
        return 0;
    }

    case plat::Event::MouseMove: {
        // 分支顺序逐条对齐 Windows 的 WM_MOUSEMOVE：
        // 面板拖动 → 分隔条 → 副图缩放 → 主图缩放 → 框选/平移/十字光标
        if (state.param_panel_dragging) {
            state.param_panel_x = (float)e.x - state.param_panel_off_x;
            state.param_panel_y = (float)e.y - state.param_panel_off_y;
            Render(state);
            return 0;
        }
        if (state.resizing) {
            const float gap = 4.f;
            const float usable = (float)state.client_h - AppState::kAxisBottom;
            if (state.resize_index == 0) {
                const float min_main = 80.f, min_sub_total = 60.f;
                float new_main_bottom = (float)e.y - gap;
                new_main_bottom = std::clamp(new_main_bottom,
                                            AppState::kTopBand + min_main,
                                            usable - min_sub_total);
                state.main_split = (new_main_bottom - AppState::kTopBand) / usable;
                state.main_split_set = true;
            } else {
                const int k = state.resize_index;
                const PaneRect& above = state.sub_rects[(size_t)k - 1];
                const PaneRect& below = state.sub_rects[(size_t)k];
                const float min_h = 24.f;
                const float yy = std::clamp((float)e.y, above.top + min_h, below.bottom - min_h);
                const float sub_total = usable - state.main_pane.bottom - gap * (float)state.sub_rects.size();
                const float unit = sub_total > 1e-6f ? sub_total : 1.f;
                const float old_sum_px = (above.bottom - above.top) + (below.bottom - below.top);
                const float sum_w = old_sum_px / unit;
                const float new_w_above = (yy - above.top) / unit;
                state.sub_weights[(size_t)k - 1] = new_w_above;
                state.sub_weights[(size_t)k] = sum_w - new_w_above;
            }
            indicator_manager::LayoutPanes(state, state.client_w, state.client_h);
            Render(state);
            return 0;
        }
        if (state.sub_vzoom_dragging) {
            const int i = state.sub_vzoom_index;
            const PaneRect& r = state.sub_rects[(size_t)i];
            const float dy = (float)e.y - state.sub_vzoom_start_y;
            const float factor = std::exp(-dy * 0.012f);
            float new_min = 0.f, new_max = 0.f;
            VZoomRange(r.top, r.bottom, state.sub_vzoom_vmin0, state.sub_vzoom_vmax0,
                       state.sub_vzoom_start_y, factor, new_min, new_max);
            if (i >= (int)state.sub_zoom_min.size()) {
                state.sub_zoom_min.resize(state.sub_rects.size(), 0.f);
                state.sub_zoom_max.resize(state.sub_rects.size(), 1.f);
                state.sub_zoomed.resize(state.sub_rects.size(), 0);
            }
            state.sub_zoom_min[(size_t)i] = new_min;
            state.sub_zoom_max[(size_t)i] = new_max;
            state.sub_zoomed[(size_t)i] = 1;
            Render(state);
            return 0;
        }
        if (state.vzoom_dragging) {
            const float dy = (float)e.y - state.vzoom_start_y;
            const float factor = std::exp(-dy * 0.012f);
            ChartView& view = state.view();
            const float h = view.PlotHeight() > 1e-6f ? view.PlotHeight() : 1e-6f;
            float f = (state.vzoom_start_y - view.PlotTop()) / h;
            f = std::clamp(f, 0.f, 1.f);
            const float lo0 = state.vzoom_price_min0;
            const float hi0 = state.vzoom_price_max0;
            const float range0 = hi0 - lo0;
            const float anchor = hi0 - f * range0;
            const float new_range = range0 / factor;
            view.SetPriceRange(anchor - (1.f - f) * new_range, anchor + f * new_range);
            indicator_manager::RebuildCost(state);
            Render(state);
            return 0;
        }
        if (state.dragging) {
            const int dx = e.x - state.drag_last_x;
            state.drag_last_x = e.x;
            state.view().PanByPixels((float)dx);
            indicator_manager::RebuildCost(state);
        } else if (e.y >= (int)AppState::kTopBand) {
            state.view().SetCrosshair((float)e.x, (float)e.y);
            const KLineSeries* bars = state.view().Data();
            const int n = bars ? (int)bars->size() : 0;
            if (n > 0) {
                state.cursor_index = std::max(0, std::min(n - 1,
                    (int)std::lround(state.view().XToIndex((float)e.x))));
                state.cursor_y = (float)e.y;
                indicator_manager::RebuildCost(state);
            }
        }
        Render(state);
        return 0;
    }

    case plat::Event::Close:
        capital_store::FlushIfDirty();
        state.renderer().Shutdown();
        return 0;

    default:
        return 0;
    }
}

} // namespace input_controller
