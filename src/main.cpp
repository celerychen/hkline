// 路线 B 骨架主程序：Win32 + Direct2D
// 功能：本地 CSV(K线) -> 指标(formula 库) -> 绘图指令中间层 -> 多 pane 渲染
//       通达信式键盘精灵：敲 KDJ → 弹出匹配列表 → 回车 → 自动画到子图
//       均线/布林等价格类指标默认叠加到主图
#include <windows.h>
#include <windowsx.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cwctype>
#include <deque>
#include <string>
#include <vector>
#include <algorithm>
#include "KLineData.h"
#include "ChartView.h"
#include "Renderer.h"
#include "LocalDataLoader.h"
#include "DrawCommand.h"
#include "IndicatorCatalog.h"
#include "formula/Formula.h"
#include "formula/DrawFunctions.h"

static Renderer             g_window_renderer;
static Renderer*            g_renderer = &g_window_renderer;
static ChartView            g_view;
static KLineSeries          g_bars;

// 指标统一走 formula 库（P1/P2）
static formula::FnCtx       g_fn_ctx;

static int g_clientW = 1280;
static int g_clientH = 720;

struct PaneRect { float top = 0.f, bottom = 0.f; };
static PaneRect              g_main_pane;
static std::vector<PaneRect> g_sub_rects;        // 与 g_sub_panes 一一对应

static bool g_dragging    = false;
static int  g_drag_last_x = 0;

// 右侧价格轴 / 底部时间轴占位
static const float kAxisRight  = 64.f;
static const float kAxisBottom = 20.f;

// 顶部工具栏条带高度
static const float kTopBand = 30.f;

// 周期工具栏（默认日线；其余先不响应）
static const wchar_t* kPeriodLabels[] = { L"5分钟", L"15分钟", L"30分钟", L"1小时",
                                          L"日线", L"周线", L"月线", L"季线", L"年线" };
static const int     kPeriodCount = (int)(sizeof(kPeriodLabels) / sizeof(kPeriodLabels[0]));
static const int     kPeriodDay   = 4;   // 日线默认
static int           g_period     = kPeriodDay;

// 菜单命令 ID
static const int kIdIndicatorBase = 1000;
static const int kIdReloadData    = 2000;
static const int kIdExportPng     = 2001;

// 工具栏按钮布局（绘制与命中共用，避免状态不同步）
struct ToolbarButton { float x0, x1; int id; const wchar_t* label; };
static std::vector<ToolbarButton> ComputeToolbar(float w) {
    std::vector<ToolbarButton> out;
    const float bw = 60.f, gap = 2.f, pad = 4.f;
    float x = pad;
    for (int i = 0; i < kPeriodCount; ++i) {
        ToolbarButton b; b.x0 = x; b.x1 = x + bw; b.id = i; b.label = kPeriodLabels[i];
        out.push_back(b); x += bw + gap;
    }
    (void)w;
    return out;
}

// 每个指标的"用户当前参数值"（跨激活保持；键盘精灵也用它）
static std::vector<std::vector<float>> g_indicator_params;
// 参数面板当前聚焦的指标（<0 表示不显示面板）
static int g_param_panel_catalog = -1;

// 键盘方向键控制的光标（数据索引）；鼠标移动也会同步它
static int   g_cursor_index = -1;
static float g_cursor_y    = 0.f;

// 参数面板的命中区域（绘制与命中共用，避免状态不同步）
struct ParamButton { int pi; float x0, x1, y0, y1; bool plus; };
struct ParamPanelLayout {
    bool  visible = false;
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    float close_x0 = 0, close_y0 = 0, close_x1 = 0, close_y1 = 0;
    std::vector<ParamButton> buttons;
};

// 计算参数面板布局（左下角，贴时间轴上方；与键盘精灵右下角错开）
static ParamPanelLayout ComputeParamPanel() {
    ParamPanelLayout L;
    if (g_param_panel_catalog < 0) return L;
    const int  catalog = g_param_panel_catalog;
    const auto schema  = indicator_catalog::ParamSchema(catalog);
    const float w = (float)g_clientW, h = (float)g_clientH;

    const float pw      = 210.f;
    const int   rows    = (int)schema.size();      // 无参数时仍有"无参数"提示行
    const float title_h = 20.f;
    const float row_h   = 20.f;
    const float pad     = 6.f;
    const float ph      = title_h + pad + ((rows > 0) ? (float)rows * row_h : row_h);

    L.x0 = 8.f;
    L.x1 = L.x0 + pw;
    L.y1 = h - kAxisBottom - 6.f;                  // 底部锚定在时间轴上方
    L.y0 = L.y1 - ph;
    L.close_x0 = L.x1 - 18.f;  L.close_y0 = L.y0 + 2.f;
    L.close_x1 = L.x1 - 4.f;   L.close_y1 = L.close_y0 + 16.f;

    float y = L.y0 + title_h + pad;
    for (int i = 0; i < rows; ++i) {
        ParamButton b1{ i, L.x0 + 4.f, L.x0 + 26.f, y + 2.f, y + 18.f, false };
        ParamButton b2{ i, L.x1 - 26.f, L.x1 - 4.f, y + 2.f, y + 18.f, true };
        L.buttons.push_back(b1);
        L.buttons.push_back(b2);
        y += row_h;
    }
    L.visible = true;
    return L;
}

// 右键框选缩放状态
static bool g_sel_dragging = false;
static int  g_sel_start_x = 0, g_sel_start_y = 0;
static int  g_sel_cur_x   = 0, g_sel_cur_y   = 0;

static D2D1_COLOR_F Col(unsigned r, unsigned g, unsigned b, float a = 1.f) {
    return D2D1::ColorF(r / 255.f, g / 255.f, b / 255.f, a);
}

// 中国习惯：涨红跌绿
static const D2D1_COLOR_F kBg       = Col(18, 20, 26);
static const D2D1_COLOR_F kGrid     = Col(40, 44, 54);
static const D2D1_COLOR_F kUp       = Col(230, 60, 60);
static const D2D1_COLOR_F kDown     = Col(0, 180, 120);
static const D2D1_COLOR_F kText     = Col(200, 205, 215);
static const D2D1_COLOR_F kCross    = Col(150, 150, 160);
static const D2D1_COLOR_F kGold     = Col(255, 200, 40);
static const D2D1_COLOR_F kPanel    = Col(32, 36, 46, 0.96f);
static const D2D1_COLOR_F kPanelSel = Col(60, 90, 140, 0.96f);

// ============================================================
// 已激活指标
// ============================================================
struct ActiveIndicator {
    int                       catalog = -1;
    indicator_catalog::Result result;
    std::vector<std::vector<uint8_t>> bar_colors;   // 柱状线每根取色（1=涨/正）
};

static ActiveIndicator              g_overlay;      // 主图叠加（均线/布林…）
static std::vector<ActiveIndicator> g_sub_panes;    // 子图列表

// ============================================================
// 键盘命令面板（对应通达信"键盘精灵"）
// ============================================================
static HWND             g_hwnd = nullptr;

static bool             g_palette_active = false;
static std::wstring     g_palette_text;
static std::vector<int> g_palette_matches;
static int              g_palette_sel = 0;

static void FormatDate(int64_t t, wchar_t* buf, size_t n);
static void UpdateWindowTitle();
static int  DumpFrame(const std::wstring& png_path);

static std::string GetExeDir() {
    wchar_t buf[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring ws(buf);
    size_t pos = ws.find_last_of(L"\\/");
    std::wstring dir = (pos == std::wstring::npos) ? L"." : ws.substr(0, pos);
    int len = WideCharToMultiByte(CP_UTF8, 0, dir.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s((size_t)(len > 0 ? len - 1 : 0), '\0');
    if (len > 0) WideCharToMultiByte(CP_UTF8, 0, dir.c_str(), -1, &s[0], len, nullptr, nullptr);
    return s;
}

static void GenerateFakeData(int count) {
    g_bars.clear();
    float price = 100.f;
    unsigned seed = 12345u;
    for (int i = 0; i < count; ++i) {
        seed = seed * 1103515245u + 12345u;
        float rnd = (float)((seed >> 16) & 0x7fff) / 32767.f;
        float drift = (rnd - 0.5f) * 4.f;
        Bar b;
        b.time  = 1700000000LL + (int64_t)i * 86400LL;
        b.open  = price;
        b.close = (price + drift > 1.f) ? price + drift : 1.f;
        b.high  = ((b.open > b.close) ? b.open : b.close) + rnd * 1.5f;
        b.low   = ((b.open < b.close) ? b.open : b.close) - (1.f - rnd) * 1.5f;
        b.volume = 1000.f + rnd * 5000.f;
        g_bars.push_back(b);
        price = b.close;
    }
}

// ============================================================
// 指标重建
// ============================================================
static void RebuildIndicator(ActiveIndicator& target, const std::vector<float>& params) {
    target.result = indicator_catalog::Result{};
    target.bar_colors.clear();
    if (target.catalog < 0 || g_fn_ctx.n <= 0) return;

    indicator_catalog::Result result;
    if (!indicator_catalog::Build(target.catalog, g_fn_ctx, params, result)) return;

    // 柱状线的每根取色（按正负 或 按 K 线涨跌）
    target.bar_colors.resize(result.lines.size());
    for (size_t line = 0; line < result.lines.size(); ++line) {
        if (result.styles[line] == indicator_catalog::LineStyle::Line) continue;
        const std::vector<float>& values = result.lines[line];
        std::vector<uint8_t>& masks = target.bar_colors[line];
        masks.resize(values.size());
        for (size_t i = 0; i < values.size(); ++i) {
            bool positive;
            if (result.styles[line] == indicator_catalog::LineStyle::BarBySign) {
                positive = (values[i] >= 0.f);
            } else {
                positive = (i < g_bars.size()) ? (g_bars[i].close >= g_bars[i].open) : true;
            }
            masks[i] = positive ? 1 : 0;
        }
    }
    target.result = std::move(result);
}

static void RebuildAllIndicators() {
    if (g_overlay.catalog >= 0)
        RebuildIndicator(g_overlay, g_indicator_params[(size_t)g_overlay.catalog]);
    for (ActiveIndicator& sub : g_sub_panes)
        if (sub.catalog >= 0)
            RebuildIndicator(sub, g_indicator_params[(size_t)sub.catalog]);
}

// 只重建某个目录索引对应的活动实例（改一个参数时调用，立即重算）
static void RebuildCatalog(int catalog) {
    if (catalog < 0) return;
    if (g_overlay.catalog == catalog) {
        RebuildIndicator(g_overlay, g_indicator_params[(size_t)catalog]);
        return;
    }
    for (ActiveIndicator& sub : g_sub_panes) {
        if (sub.catalog == catalog) {
            RebuildIndicator(sub, g_indicator_params[(size_t)catalog]);
            return;
        }
    }
}

static void UpdateIndicators() {
    g_fn_ctx = formula::FnCtx{ &g_bars, (int)g_bars.size() };
    if (g_fn_ctx.n <= 0) return;

    RebuildAllIndicators();
}

// ============================================================
// 布局：主图 + N 个子图
// ============================================================
static void LayoutPanes(int w, int h) {
    const float gap    = 4.f;
    const float usable = (float)h - kAxisBottom;
    const int   sub_count = (int)g_sub_panes.size();

    float main_ratio = 1.f;
    if (sub_count == 1)      main_ratio = 0.62f;
    else if (sub_count == 2) main_ratio = 0.52f;
    else if (sub_count >= 3) main_ratio = 0.42f;

    g_main_pane.top    = kTopBand;   // 让出顶部工具栏条带
    g_main_pane.bottom = usable * main_ratio;

    g_sub_rects.assign((size_t)sub_count, PaneRect{});
    if (sub_count > 0) {
        const float sub_total = usable - g_main_pane.bottom - gap * (float)sub_count;
        const float each = sub_total / (float)sub_count;
        float top = g_main_pane.bottom;
        for (int i = 0; i < sub_count; ++i) {
            g_sub_rects[(size_t)i].top    = top + gap;
            g_sub_rects[(size_t)i].bottom = g_sub_rects[(size_t)i].top + each;
            top = g_sub_rects[(size_t)i].bottom;
        }
    }

    g_view.SetPlotRect(0.f, g_main_pane.top, (float)w - kAxisRight, g_main_pane.bottom);
}

static void PrepareView() {
    g_view.SetData(&g_bars);
    g_view.SetViewport(g_clientW, g_clientH);
    LayoutPanes(g_clientW, g_clientH);
    g_view.ShowLastBars(120);
    g_view.RecalcPriceRange();
    // 光标默认在最新一根（与通达信一致），纵向取主图中间
    g_cursor_index = (int)g_bars.size() - 1;
    g_cursor_y     = g_main_pane.top + (g_main_pane.bottom - g_main_pane.top) * 0.5f;
}

// ============================================================
// 指标激活（键盘精灵确认 / 命令行参数 / 菜单）
// ============================================================
// 确保某指标处于激活态（不自动取关），并把它设为参数面板的聚焦对象。
static void ActivateIndicator(int catalog_index) {
    if (catalog_index < 0 || catalog_index >= indicator_catalog::Count()) return;

    const indicator_catalog::Entry& entry = indicator_catalog::At(catalog_index);
    if (entry.placement == indicator_catalog::Placement::MainOverlay) {
        if (g_overlay.catalog != catalog_index) {
            g_overlay.catalog = catalog_index;
            RebuildIndicator(g_overlay, g_indicator_params[(size_t)catalog_index]);
        }
    } else {
        bool found = false;
        for (const ActiveIndicator& sub : g_sub_panes) {
            if (sub.catalog == catalog_index) { found = true; break; }
        }
        if (!found) {
            if ((int)g_sub_panes.size() >= 3) g_sub_panes.erase(g_sub_panes.begin());
            ActiveIndicator item;
            item.catalog = catalog_index;
            g_sub_panes.push_back(std::move(item));
            RebuildIndicator(g_sub_panes.back(), g_indicator_params[(size_t)catalog_index]);
        }
    }

    g_param_panel_catalog = catalog_index;   // 弹出（聚焦）该指标的参数面板
    LayoutPanes(g_clientW, g_clientH);
    g_view.RecalcPriceRange();
    UpdateWindowTitle();
}

// 移除某指标（参数面板右上 × 调用）
static void DeactivateIndicator(int catalog_index) {
    if (catalog_index < 0) return;
    if (g_overlay.catalog == catalog_index) {
        g_overlay.catalog = -1;
    } else {
        for (size_t i = 0; i < g_sub_panes.size(); ++i) {
            if (g_sub_panes[i].catalog == catalog_index) {
                g_sub_panes.erase(g_sub_panes.begin() + (ptrdiff_t)i);
                break;
            }
        }
    }
    if (g_param_panel_catalog == catalog_index) g_param_panel_catalog = -1;
    LayoutPanes(g_clientW, g_clientH);
    g_view.RecalcPriceRange();
    UpdateWindowTitle();
}

// 调整某个指标的第 pi 个参数（-1 减一档 / +1 加一档），立即重算
static void AdjustParam(int catalog_index, int pi, int dir) {
    if (catalog_index < 0) return;
    const std::vector<indicator_catalog::ParamSpec> schema =
        indicator_catalog::ParamSchema(catalog_index);
    if (pi < 0 || pi >= (int)schema.size()) return;

    float v = g_indicator_params[(size_t)catalog_index][(size_t)pi]
            + (float)dir * schema[(size_t)pi].step;
    if (v < schema[(size_t)pi].min) v = schema[(size_t)pi].min;
    if (v > schema[(size_t)pi].max) v = schema[(size_t)pi].max;
    v = std::round(v / schema[(size_t)pi].step) * schema[(size_t)pi].step;   // 对齐步长
    g_indicator_params[(size_t)catalog_index][(size_t)pi] = v;

    RebuildCatalog(catalog_index);
    UpdateWindowTitle();
    InvalidateRect(g_hwnd, nullptr, FALSE);
}

// 命令行：--indicators VOL,KDJ,MACD（主图类指标作为叠加）
static void ApplyIndicatorList(const std::wstring& list) {
    // 主图叠加保持默认（MA），只有列表里显式给了主图类指标才替换
    g_sub_panes.clear();

    size_t start = 0;
    while (start <= list.size()) {
        size_t comma = list.find(L',', start);
        if (comma == std::wstring::npos) comma = list.size();
        std::wstring token = list.substr(start, comma - start);
        while (!token.empty() && (token.front() == L' ' || token.front() == L'\t')) token.erase(token.begin());
        while (!token.empty() && (token.back() == L' ' || token.back() == L'\t')) token.pop_back();

        const int index = indicator_catalog::FindByCode(token);
        if (index >= 0) {
            if (indicator_catalog::At(index).placement == indicator_catalog::Placement::MainOverlay) {
                g_overlay.catalog = index;
            } else if ((int)g_sub_panes.size() < 3) {
                ActiveIndicator item;
                item.catalog = index;
                g_sub_panes.push_back(std::move(item));
            }
        }
        if (comma >= list.size()) break;
        start = comma + 1;
    }

    RebuildAllIndicators();
    LayoutPanes(g_clientW, g_clientH);
    g_view.RecalcPriceRange();
}

// 把当前指标组合写进窗口标题（既是 UX，也让自动化可以读到状态）
static void UpdateWindowTitle() {
    if (g_hwnd == nullptr) return;
    std::wstring title = L"KLine Engine";
    title += L" | 主图: ";
    title += (g_overlay.catalog >= 0) ? indicator_catalog::At(g_overlay.catalog).code : L"无";
    title += L" | 子图: ";
    if (g_sub_panes.empty()) {
        title += L"无";
    } else {
        for (size_t i = 0; i < g_sub_panes.size(); ++i) {
            if (i > 0) title += L",";
            title += indicator_catalog::At(g_sub_panes[i].catalog).code;
        }
    }
    SetWindowTextW(g_hwnd, title.c_str());
}

static void PaletteOpen() {
    g_palette_active = true;
    g_palette_text.clear();
    g_palette_matches = indicator_catalog::Search(L"");
    g_palette_sel = 0;
}

static void PaletteRefresh() {
    g_palette_matches = indicator_catalog::Search(g_palette_text);
    if (g_palette_matches.empty()) {
        g_palette_sel = 0;
        return;
    }
    if (g_palette_sel < 0) g_palette_sel = 0;
    if (g_palette_sel >= (int)g_palette_matches.size())
        g_palette_sel = (int)g_palette_matches.size() - 1;
}

static void PaletteConfirm() {
    if (!g_palette_matches.empty() && g_palette_sel >= 0 &&
        g_palette_sel < (int)g_palette_matches.size()) {
        ActivateIndicator(g_palette_matches[(size_t)g_palette_sel]);
    }
    g_palette_active = false;
}

// 键盘输入的唯一样板：WM_CHAR 和 --keys（自动化验证）都走这里
static void HandleCommandChar(wchar_t ch) {
    if (!g_palette_active) {
        if (std::iswalnum((wint_t)ch)) {          // 敲字母/数字即唤起键盘精灵
            PaletteOpen();
            g_palette_text.push_back((wchar_t)std::towupper(ch));
            PaletteRefresh();
        }
        return;
    }

    if (ch == L'\r') {
        PaletteConfirm();
    } else if (ch == L'\b') {
        if (!g_palette_text.empty()) g_palette_text.pop_back();
        PaletteRefresh();
    } else if (ch == 0x1B) {
        g_palette_active = false;
    } else if (std::iswalnum((wint_t)ch)) {
        g_palette_text.push_back((wchar_t)std::towupper(ch));
        PaletteRefresh();
    }
}

// ============================================================
// 绘图指令构建（中间层）
// ============================================================
static std::vector<drawcmd::PaneMapping> g_pane_maps;   // [0]=主图, [i+1]=子图 i

static drawcmd::DrawCommand MakeFillRect(float l, float t, float r, float b,
                                         D2D1_COLOR_F color, int z) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::FillRect;
    command.z = z;
    command.rect[0] = l; command.rect[1] = t; command.rect[2] = r; command.rect[3] = b;
    command.style.color = color;
    return command;
}

static drawcmd::DrawCommand MakeStrokeRect(float l, float t, float r, float b,
                                           D2D1_COLOR_F color, float stroke, int z) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::StrokeRect;
    command.z = z;
    command.rect[0] = l; command.rect[1] = t; command.rect[2] = r; command.rect[3] = b;
    command.style.color = color;
    command.style.stroke = stroke;
    return command;
}

static drawcmd::DrawCommand MakeLineSeg(float x1, float y1, float x2, float y2,
                                        D2D1_COLOR_F color, int z) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::LineSeg;
    command.z = z;
    command.rect[0] = x1; command.rect[1] = y1; command.rect[2] = x2; command.rect[3] = y2;
    command.style.color = color;
    command.style.stroke = 1.f;
    return command;
}

static drawcmd::DrawCommand MakeText(float x, float y, const wchar_t* text,
                                     D2D1_COLOR_F color, int z) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::Text;
    command.z = z;
    command.text = text;
    command.text_x = x;
    command.text_y = y;
    command.style.color = color;
    return command;
}

static drawcmd::DrawCommand MakeClip(float l, float t, float r, float b) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::ClipPush;
    command.rect[0] = l; command.rect[1] = t; command.rect[2] = r; command.rect[3] = b;
    return command;
}

static drawcmd::DrawCommand MakeClipPop() {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::ClipPop;
    return command;
}

static drawcmd::DrawCommand MakeLineSeries(int pane, const std::vector<float>& values,
                                           D2D1_COLOR_F color) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::Line;
    command.pane = pane;
    command.z = drawcmd::Z_SERIES;
    command.values.y1 = values.empty() ? nullptr : values.data();
    command.values.count = (int)values.size();
    command.style.color = color;
    command.style.stroke = 1.f;
    return command;
}

static drawcmd::DrawCommand MakeBarSeries(int pane, const float* values, int count,
                                          const uint8_t* color_index, float bar_width,
                                          D2D1_COLOR_F up, D2D1_COLOR_F down,
                                          float baseline, float min_height) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::BarV;
    command.pane = pane;
    command.z = drawcmd::Z_SERIES;
    command.values.y1 = values;
    command.values.count = count;
    command.color_index = color_index;
    command.style.bar_width = bar_width;
    command.style.color = up;
    command.style.color2 = down;
    command.style.baseline = baseline;
    command.style.min_height = min_height;
    command.style.hollow = false;      // 默认实心（STICKLINE 会按 EMPTY 覆盖）
    return command;
}

// 计算指标在可见区内的量程
static void ComputeRange(const indicator_catalog::Result& result, int first, int last,
                         float& vmin, float& vmax) {
    float low  = 1e30f;
    float high = -1e30f;
    for (const std::vector<float>& line : result.lines) {
        if (line.empty()) continue;
        const int from = (first > 0) ? first : 0;
        const int to   = (last < (int)line.size() - 1) ? last : (int)line.size() - 1;
        for (int i = from; i <= to; ++i) {
            const float value = line[(size_t)i];
            if (!IsValid(value)) continue;
            if (value < low)  low = value;
            if (value > high) high = value;
        }
    }

    if (result.fixed_range) {
        vmin = result.range_min;
        vmax = result.range_max;
        return;
    }
    if (low > high) { vmin = 0.f; vmax = 1.f; return; }   // 无有效值

    // 柱状 / 带 0 轴的指标要把基准值纳入量程
    bool needs_baseline = result.show_zero_line;
    for (indicator_catalog::LineStyle style : result.styles)
        if (style != indicator_catalog::LineStyle::Line) needs_baseline = true;
    if (needs_baseline) {
        if (result.baseline < low)  low = result.baseline;
        if (result.baseline > high) high = result.baseline;
    }
    if (result.from_zero && low > 0.f) low = 0.f;

    if (high - low < 1e-6f) high = low + 1.f;
    vmin = low;
    vmax = high;
}

static void BuildFrame(std::vector<drawcmd::DrawCommand>& commands,
                      std::deque<std::wstring>& text_pool,
                      std::vector<std::vector<uint8_t>>& mask_scratch,
                      std::vector<std::vector<float>>& float_scratch) {
    const float w = (float)g_clientW;
    const float h = (float)g_clientH;

    commands.push_back(MakeFillRect(0, 0, w, h, kBg, drawcmd::Z_BACKGROUND));

    // ---- 顶部工具栏（周期切换）----
    commands.push_back(MakeFillRect(0, 0, w, kTopBand, Col(26, 29, 38), drawcmd::Z_BACKGROUND));
    {
        const auto tbtns = ComputeToolbar(w);
        for (const auto& b : tbtns) {
            const bool  selected = (b.id == g_period);
            const D2D1_COLOR_F bg = selected ? kPanelSel : kPanel;
            const D2D1_COLOR_F tx = selected ? kGold    : kText;
            commands.push_back(MakeFillRect(b.x0, 4.f, b.x1, kTopBand - 4.f, bg, drawcmd::Z_CURSOR));
            const float label_w = (float)wcslen(b.label) * 12.f;
            text_pool.push_back(b.label);
            commands.push_back(MakeText(b.x0 + (b.x1 - b.x0 - label_w) * 0.5f,
                                       kTopBand * 0.5f - 6.f,
                                       text_pool.back().c_str(), tx, drawcmd::Z_CURSOR));
        }
    }
    commands.push_back(MakeLineSeg(0, kTopBand, w, kTopBand, kGrid, drawcmd::Z_BACKGROUND));

    const int first = g_view.FirstVisibleIndex();
    const int last  = g_view.LastVisibleIndex();
    if (last < first) return;

    const float bar_w  = g_view.BarWidth();
    const float draw_w = (bar_w - 1.f > 1.f) ? bar_w - 1.f : 1.f;
    const int   sub_count = (int)g_sub_panes.size();

    // ---- pane 映射 ----
    g_pane_maps.assign((size_t)sub_count + 1, drawcmd::PaneMapping{});

    g_pane_maps[0].x_origin    = g_view.IndexToX(0.f);
    g_pane_maps[0].bar_spacing = bar_w;
    g_pane_maps[0].top         = g_main_pane.top;
    g_pane_maps[0].bottom      = g_main_pane.bottom;
    g_pane_maps[0].vmin        = g_view.PriceMin();
    g_pane_maps[0].vmax        = g_view.PriceMax();
    g_pane_maps[0].view        = &g_view;

    for (int s = 0; s < sub_count; ++s) {
        float vmin = 0.f;
        float vmax = 1.f;
        ComputeRange(g_sub_panes[(size_t)s].result, first, last, vmin, vmax);

        drawcmd::PaneMapping& mapping = g_pane_maps[(size_t)s + 1];
        mapping.x_origin    = g_view.IndexToX(0.f);
        mapping.bar_spacing = bar_w;
        mapping.top         = g_sub_rects[(size_t)s].top;
        mapping.bottom      = g_sub_rects[(size_t)s].bottom;
        mapping.vmin        = vmin;
        mapping.vmax        = vmax;
    }

    // ---- 主图网格 + 右侧价格刻度 ----
    for (int i = 0; i <= 4; ++i) {
        const float y = g_main_pane.top + (g_main_pane.bottom - g_main_pane.top) * (float)i / 4.f;
        commands.push_back(MakeLineSeg(0, y, w - kAxisRight, y, kGrid, drawcmd::Z_GRID));

        wchar_t buffer[32];
        swprintf_s(buffer, L"%.2f", g_view.YToPrice(y));
        text_pool.emplace_back(buffer);
        commands.push_back(MakeText(w - kAxisRight + 4.f, y - 7.f, text_pool.back().c_str(),
                                    kText, drawcmd::Z_GRID));
    }
    commands.push_back(MakeLineSeg(w - kAxisRight, 0, w - kAxisRight, h - kAxisBottom,
                                   kGrid, drawcmd::Z_GRID));

    // ---- 主图：K 线 + 叠加指标 ----
    commands.push_back(MakeClip(0, g_main_pane.top, w, g_main_pane.bottom));
    {
        drawcmd::DrawCommand candle;
        candle.prim = drawcmd::Prim::KLine;
        candle.pane = 0;
        candle.z    = drawcmd::Z_KLINE;
        candle.values.bars  = &g_bars;
        candle.values.count = (int)g_bars.size();
        candle.style.bar_width = draw_w;
        candle.style.color  = kUp;
        candle.style.color2 = kDown;
        candle.style.hollow = true;
        commands.push_back(candle);
    }
    for (size_t line = 0; line < g_overlay.result.lines.size(); ++line) {
        commands.push_back(MakeLineSeries(0, g_overlay.result.lines[line],
                                          g_overlay.result.colors[line]));
    }
    commands.push_back(MakeClipPop());

    // ---- 子图 ----
    for (int s = 0; s < sub_count; ++s) {
        const ActiveIndicator& item = g_sub_panes[(size_t)s];
        const int pane = s + 1;
        const drawcmd::PaneMapping& mapping = g_pane_maps[(size_t)pane];

        commands.push_back(MakeClip(0, mapping.top, w, mapping.bottom));

        if (item.result.show_zero_line) {
            const float y_zero = mapping.ValueToY(item.result.baseline);
            commands.push_back(MakeLineSeg(0, y_zero, w, y_zero, kGrid, drawcmd::Z_GRID));
        }

        for (size_t line = 0; line < item.result.lines.size(); ++line) {
            const std::vector<float>& values = item.result.lines[line];
            const uint8_t* color_index =
                (line < item.bar_colors.size() && !item.bar_colors[line].empty())
                    ? item.bar_colors[line].data()
                    : nullptr;
            if (item.result.styles[line] == indicator_catalog::LineStyle::Line) {
                commands.push_back(MakeLineSeries(pane, values, item.result.colors[line]));
            } else {
                commands.push_back(MakeBarSeries(pane, values.empty() ? nullptr : values.data(),
                                                (int)values.size(), color_index, draw_w,
                                                kUp, kDown, item.result.baseline, 1.f));
            }
        }

        if (!item.result.title.empty()) {
            commands.push_back(MakeText(4, mapping.top + 1.f, item.result.title.c_str(),
                                        kText, drawcmd::Z_OVERLAY));
        }

        commands.push_back(MakeClipPop());
    }

    // ---- pane 分隔线 ----
    for (int s = 0; s < sub_count; ++s) {
        const float y = g_sub_rects[(size_t)s].top - 2.f;
        commands.push_back(MakeLineSeg(0, y, w - kAxisRight, y, kGrid, drawcmd::Z_GRID));
    }

    // ---- 底部时间轴 ----
    {
        const float plot_w = w - kAxisRight;
        int step = std::max(1, (int)std::ceil(96.f / (bar_w > 1.f ? bar_w : 1.f)));
        int index = (first / step) * step;
        if (index < first) index += step;
        const float text_y = (float)g_clientH - kAxisBottom + 2.f;
        const float tick_from = (sub_count > 0) ? g_sub_rects.back().bottom : g_main_pane.bottom;
        for (; index <= last; index += step) {
            const float x = g_view.IndexToX((float)index);
            if (x < 0.f || x > plot_w) continue;
            commands.push_back(MakeLineSeg(x, tick_from, x, tick_from + 3.f, kGrid, drawcmd::Z_GRID));
            wchar_t buffer[32];
            FormatDate(g_bars[(size_t)index].time, buffer, 32);
            text_pool.emplace_back(buffer);
            commands.push_back(MakeText(x - 34.f, text_y, text_pool.back().c_str(),
                                        kText, drawcmd::Z_OVERLAY));
        }
    }

    // ---- 十字光标 ----
    if (g_view.HasCrosshair()) {
        const float cross_x = g_view.CrossX();
        const float cross_y = g_view.CrossY();
        commands.push_back(MakeLineSeg(cross_x, 0, cross_x, h, kCross, drawcmd::Z_CURSOR));
        if (cross_y >= g_main_pane.top && cross_y <= g_main_pane.bottom)
            commands.push_back(MakeLineSeg(0, cross_y, w, cross_y, kCross, drawcmd::Z_CURSOR));

        const int index = g_view.CrossIndex();
        if (index >= 0 && index < (int)g_bars.size()) {
            const Bar& bar = g_bars[(size_t)index];
            wchar_t buffer[256];
            swprintf_s(buffer, L"Date %lld   O %.2f   H %.2f   L %.2f   C %.2f   V %.0f",
                       (long long)bar.time, bar.open, bar.high, bar.low, bar.close, bar.volume);
            text_pool.emplace_back(buffer);
            // 移到工具栏右侧空白处（与按钮同高），右对齐，避免遮挡 K 线
            const float date_text_w = (float)wcslen(buffer) * 7.0f;
            float date_x = w - 8.f - date_text_w;
            if (date_x < 568.f) date_x = 568.f;   // 不压到周期按钮
            commands.push_back(MakeText(date_x, kTopBand * 0.5f - 6.f,
                                       text_pool.back().c_str(), kText, drawcmd::Z_CURSOR));
        }
    }

    // ---- 框选矩形 ----
    if (g_sel_dragging) {
        const float x1 = (float)((g_sel_start_x < g_sel_cur_x) ? g_sel_start_x : g_sel_cur_x);
        const float x2 = (float)((g_sel_start_x < g_sel_cur_x) ? g_sel_cur_x : g_sel_start_x);
        const float y1 = (float)((g_sel_start_y < g_sel_cur_y) ? g_sel_start_y : g_sel_cur_y);
        const float y2 = (float)((g_sel_start_y < g_sel_cur_y) ? g_sel_cur_y : g_sel_start_y);
        commands.push_back(MakeFillRect(x1, y1, x2, y2, Col(100, 160, 255, 0.18f),
                                        drawcmd::Z_OVERLAY));
        commands.push_back(MakeStrokeRect(x1, y1, x2, y2, Col(120, 180, 255, 0.9f), 1.f,
                                         drawcmd::Z_OVERLAY));
    }

    // ---- 键盘命令面板（键盘精灵）：锚定右下角，贴时间轴上方（与通达信一致）----
    if (g_palette_active) {
        const float row_h   = 20.f;
        const int   max_rows = 8;
        const int   row_count = std::min((int)g_palette_matches.size(), max_rows);
        const float panel_w = 320.f;
        const float panel_h = row_h * (float)(row_count + 1) + 8.f;
        const float panel_x = w - panel_w - 8.f;
        const float panel_y = (h - kAxisBottom - 6.f) - panel_h;

        commands.push_back(MakeFillRect(panel_x, panel_y, panel_x + panel_w, panel_y + panel_h,
                                        kPanel, drawcmd::Z_CURSOR));
        commands.push_back(MakeStrokeRect(panel_x, panel_y, panel_x + panel_w, panel_y + panel_h,
                                          kCross, 1.f, drawcmd::Z_CURSOR));

        // 输入行
        text_pool.push_back(L"> " + g_palette_text + L"_");
        commands.push_back(MakeText(panel_x + 6.f, panel_y + 4.f, text_pool.back().c_str(),
                                    kGold, drawcmd::Z_CURSOR));

        // 候选列表
        for (int r = 0; r < row_count; ++r) {
            const int catalog_index = g_palette_matches[(size_t)r];
            const indicator_catalog::Entry& entry = indicator_catalog::At(catalog_index);
            const float row_y = panel_y + row_h * (float)(r + 1) + 2.f;

            if (r == g_palette_sel) {
                commands.push_back(MakeFillRect(panel_x + 3.f, row_y - 1.f,
                                                panel_x + panel_w - 3.f, row_y + row_h - 3.f,
                                                kPanelSel, drawcmd::Z_CURSOR));
            }

            std::wstring row = std::wstring(entry.code) + L"   " + entry.name;
            if (entry.placement == indicator_catalog::Placement::MainOverlay) row += L"   [主图]";
            text_pool.push_back(row);
            commands.push_back(MakeText(panel_x + 8.f, row_y, text_pool.back().c_str(),
                                        kText, drawcmd::Z_CURSOR));
        }

        if (row_count == 0) {
            text_pool.emplace_back(L"（无匹配指标）");
            commands.push_back(MakeText(panel_x + 8.f, panel_y + row_h + 2.f,
                                        text_pool.back().c_str(), kText, drawcmd::Z_CURSOR));
        }
    }

    // ---- 参数面板（指标参数实时调节）----
    {
        const ParamPanelLayout L = ComputeParamPanel();
        if (L.visible) {
            const int catalog = g_param_panel_catalog;
            commands.push_back(MakeFillRect(L.x0, L.y0, L.x1, L.y1, kPanel, drawcmd::Z_CURSOR));
            commands.push_back(MakeStrokeRect(L.x0, L.y0, L.x1, L.y1, kCross, 1.f,
                                              drawcmd::Z_CURSOR));

            // 标题（含当前参数）
            const std::wstring title =
                L"参数: " + indicator_catalog::ParamTitle(catalog, g_indicator_params[(size_t)catalog]);
            text_pool.push_back(title);
            commands.push_back(MakeText(L.x0 + 4.f, L.y0 + 2.f, text_pool.back().c_str(),
                                        kGold, drawcmd::Z_CURSOR));

            // 关闭 / 移除按钮
            commands.push_back(MakeFillRect(L.close_x0, L.close_y0, L.close_x1, L.close_y1,
                                            kPanelSel, drawcmd::Z_CURSOR));
            text_pool.emplace_back(L"×");
            commands.push_back(MakeText(L.close_x0 + 4.f, L.close_y0 + 1.f,
                                        text_pool.back().c_str(), kText, drawcmd::Z_CURSOR));

            const auto schema = indicator_catalog::ParamSchema(catalog);
            if (schema.empty()) {
                text_pool.emplace_back(L"（该指标无参数）");
                commands.push_back(MakeText(L.x0 + 28.f, L.y0 + 20.f + 6.f,
                                            text_pool.back().c_str(), kText, drawcmd::Z_CURSOR));
            } else {
                float y = L.y0 + 20.f + 6.f;
                for (int i = 0; i < (int)schema.size(); ++i) {
                    const float val = g_indicator_params[(size_t)catalog][(size_t)i];

                    // 减 / 加 按钮框
                    commands.push_back(MakeFillRect(L.x0 + 4.f, y + 2.f, L.x0 + 26.f, y + 18.f,
                                                    kPanelSel, drawcmd::Z_CURSOR));
                    commands.push_back(MakeFillRect(L.x1 - 26.f, y + 2.f, L.x1 - 4.f, y + 18.f,
                                                    kPanelSel, drawcmd::Z_CURSOR));
                    text_pool.emplace_back(L"-");
                    commands.push_back(MakeText(L.x0 + 12.f, y + 3.f, text_pool.back().c_str(),
                                                kText, drawcmd::Z_CURSOR));
                    text_pool.emplace_back(L"+");
                    commands.push_back(MakeText(L.x1 - 18.f, y + 3.f, text_pool.back().c_str(),
                                                kText, drawcmd::Z_CURSOR));

                    // 参数名 + 值
                    std::wstring valstr = std::wstring(schema[(size_t)i].name) + L": ";
                    {
                        float v = val;
                        if (std::fabs(v - std::round(v)) < 1e-4f) {
                            wchar_t vb[32]; swprintf_s(vb, L"%d", (int)std::round(v));
                            valstr += vb;
                        } else {
                            wchar_t vb[32]; swprintf_s(vb, L"%.2f", v);
                            valstr += vb;
                        }
                    }
                    text_pool.push_back(valstr);
                    commands.push_back(MakeText(L.x0 + 30.f, y + 3.f, text_pool.back().c_str(),
                                                kText, drawcmd::Z_CURSOR));
                    y += 20.f;
                }
            }
        }
    }
}

static void DrawChart() {
    std::vector<drawcmd::DrawCommand> commands;
    commands.reserve(220);
    std::deque<std::wstring> text_pool;      // 指令里的 text 指针指向这里（deque 引用稳定）
    std::vector<std::vector<uint8_t>> mask_scratch;
    std::vector<std::vector<float>>   float_scratch;

    BuildFrame(commands, text_pool, mask_scratch, float_scratch);
    drawcmd::Execute(*g_renderer, commands,
                     g_pane_maps.empty() ? nullptr : g_pane_maps.data(),
                     (int)g_pane_maps.size(),
                     g_view.FirstVisibleIndex(), g_view.LastVisibleIndex());
}

static void FormatDate(int64_t t, wchar_t* buf, size_t n) {
    if (t > 10000000LL && t < 100000000LL) {          // YYYYMMDD
        int y = (int)(t / 10000);
        int m = (int)((t / 100) % 100);
        int d = (int)(t % 100);
        swprintf_s(buf, n, L"%04d-%02d-%02d", y, m, d);
    } else {                                           // Unix 秒
        time_t tt = (time_t)t;
        struct tm tmv{};
        localtime_s(&tmv, &tt);
        swprintf_s(buf, n, L"%04d-%02d-%02d", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday);
    }
}

// ============================================================
// 窗口过程
// ============================================================
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_SIZE: {
        g_clientW = LOWORD(lp);
        g_clientH = HIWORD(lp);
        g_renderer->Resize((UINT)g_clientW, (UINT)g_clientH);
        if (g_clientW > 0 && g_clientH > 0) {
            // 在 plot rect 改变前，记录当前可见根数与右边缘锚点
            const float oldPlotW = g_view.PlotWidth();
            const float oldBarW  = g_view.BarWidth();
            const float rightAnchor = g_view.XToIndex(g_view.PlotRight());
            const int visible = (oldBarW > 1e-6f && oldPlotW > 1e-6f)
                                   ? std::max(1, (int)std::round(oldPlotW / oldBarW))
                                   : 0;
            g_view.SetViewport(g_clientW, g_clientH);
            LayoutPanes(g_clientW, g_clientH);
            if (visible > 0) g_view.Reflow(visible, rightAnchor);
            g_view.RecalcPriceRange();
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_CHAR: {
        HandleCommandChar((wchar_t)wp);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_KEYDOWN: {
        if (g_palette_active) {
            // 键盘精灵激活时：方向键只在候选列表里上下选，Esc 关闭
            if (wp == VK_DOWN) {
                if (g_palette_sel + 1 < (int)g_palette_matches.size()) ++g_palette_sel;
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (wp == VK_UP) {
                if (g_palette_sel > 0) --g_palette_sel;
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (wp == VK_ESCAPE) {
                g_palette_active = false;
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            break;  // 其它键交给默认处理
        }

        // 视图态：方向键缩放 / 移动光标，与通达信一致
        //   ↑ 放大（可见根数减少、柱变宽）  ↓ 缩小（绕屏幕中心为锚点）
        //   ←/→ 移动十字光标：光标在视图内移动时视图不动；
        //        仅当光标顶到视图左/右边缘、再继续同向移动时，视图才滚动一根
        //        （左边缘→最右根移出看更早；右边缘→最左根移出看更新）
        const float center_x = g_view.PlotLeft() + g_view.PlotWidth() * 0.5f;
        const int   n        = (int)g_bars.size();
        switch (wp) {
            case VK_UP:
                g_view.ZoomAtPixel(center_x, 1.15f);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            case VK_DOWN:
                g_view.ZoomAtPixel(center_x, 1.f / 1.15f);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            case VK_LEFT: {
                if (n <= 0) break;
                int idx = (g_cursor_index >= 0) ? g_cursor_index : g_view.LastVisibleIndex();
                int new_idx = idx - 1;
                if (new_idx < g_view.FirstVisibleIndex())
                    g_view.PanByPixels(g_view.BarWidth());   // 视图左移一根，最右根移出
                new_idx = std::max(0, std::min(new_idx, n - 1));
                g_cursor_index = new_idx;
                g_view.SetCrosshair(g_view.IndexToX((float)new_idx), g_cursor_y);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            case VK_RIGHT: {
                if (n <= 0) break;
                int idx = (g_cursor_index >= 0) ? g_cursor_index : g_view.FirstVisibleIndex();
                int new_idx = idx + 1;
                if (new_idx > g_view.LastVisibleIndex())
                    g_view.PanByPixels(-g_view.BarWidth());  // 视图右移一根，最左根移出
                new_idx = std::max(0, std::min(new_idx, n - 1));
                g_cursor_index = new_idx;
                g_view.SetCrosshair(g_view.IndexToX((float)new_idx), g_cursor_y);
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
        g_view.ZoomAtPixel((float)pt.x, factor);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_LBUTTONDOWN: {
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        if (y < (int)kTopBand) {                       // 命中顶部工具栏
            const auto tbtns = ComputeToolbar((float)g_clientW);
            for (const auto& b : tbtns) {
                if (x >= (int)b.x0 && x <= (int)b.x1) {
                    g_period = b.id;                   // 仅切换选中高亮，其余暂不响应
                    InvalidateRect(hwnd, nullptr, FALSE);
                    break;
                }
            }
            return 0;
        }

        // 命中参数面板（关闭 / +/-）：优先于图表拖拽
        if (g_param_panel_catalog >= 0) {
            const ParamPanelLayout L = ComputeParamPanel();
            if (L.visible) {
                if (x >= (int)L.close_x0 && x <= (int)L.close_x1 &&
                    y >= (int)L.close_y0 && y <= (int)L.close_y1) {
                    DeactivateIndicator(g_param_panel_catalog);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                for (const auto& b : L.buttons) {
                    if (x >= (int)b.x0 && x <= (int)b.x1 &&
                        y >= (int)b.y0 && y <= (int)b.y1) {
                        AdjustParam(g_param_panel_catalog, b.pi, b.plus ? 1 : -1);
                        return 0;
                    }
                }
                if (x >= (int)L.x0 && x <= (int)L.x1 &&
                    y >= (int)L.y0 && y <= (int)L.y1) {
                    return 0;                          // 点面板空白处：不触发图表拖拽
                }
            }
        }

        g_dragging = true;
        g_drag_last_x = x;
        SetCapture(hwnd);
        return 0;
    }

    case WM_LBUTTONUP:
        g_dragging = false;
        ReleaseCapture();
        return 0;

    case WM_RBUTTONDOWN:
        g_sel_dragging = true;
        g_sel_start_x = g_sel_cur_x = GET_X_LPARAM(lp);
        g_sel_start_y = g_sel_cur_y = GET_Y_LPARAM(lp);
        SetCapture(hwnd);
        return 0;

    case WM_RBUTTONUP:
        if (g_sel_dragging) {
            g_sel_dragging = false;
            const int x1 = g_sel_start_x;
            const int x2 = g_sel_cur_x;
            const int dx_sel = x2 - x1;
            if (dx_sel > 8 || dx_sel < -8) {
                float i0 = g_view.XToIndex((float)((x1 < x2) ? x1 : x2));
                float i1 = g_view.XToIndex((float)((x1 < x2) ? x2 : x1));
                g_view.ZoomToIndexRange(i0, i1);
            }
            ReleaseCapture();
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_MOUSEMOVE: {
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        if (g_sel_dragging) {
            g_sel_cur_x = x;
            g_sel_cur_y = y;
        } else if (g_dragging) {
            const int dx = x - g_drag_last_x;
            g_drag_last_x = x;
            g_view.PanByPixels((float)dx);
        } else if (y >= (int)kTopBand) {
            g_view.SetCrosshair((float)x, (float)y);
            // 同步键盘光标位置（数据索引 + 纵向像素）
            const int n = (int)g_bars.size();
            if (n > 0) {
                g_cursor_index = std::max(0, std::min(n - 1,
                    (int)std::lround(g_view.XToIndex((float)x))));
                g_cursor_y = (float)y;
            }
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        g_renderer->Begin();
        DrawChart();
        g_renderer->End();
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_COMMAND: {
        const int id = (int)LOWORD(wp);
        if (id >= kIdIndicatorBase && id < kIdIndicatorBase + indicator_catalog::Count()) {
            // 指标菜单：把选中的指标画到主图叠加或子图
            ActivateIndicator(id - kIdIndicatorBase);
            InvalidateRect(hwnd, nullptr, FALSE);
        } else if (id == kIdReloadData) {
            std::string csvPath = GetExeDir() + "\\data\\sh000001_daily.csv";
            g_bars.clear();
            if (LoadBaostockCsv(csvPath, g_bars)) {
                UpdateIndicators();
                PrepareView();
                InvalidateRect(hwnd, nullptr, FALSE);
            } else {
                MessageBoxA(hwnd, "重新加载数据失败", "Data", MB_ICONWARNING);
            }
        } else if (id == kIdExportPng) {
            std::wstring png = std::wstring(GetExeDir().begin(), GetExeDir().end()) + L"\\export.png";
            DumpFrame(png);
        }
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

// ============================================================
// 命令行：--dump <png>   --indicators VOL,KDJ,MACD
// ============================================================
static bool ParseDumpPath(std::wstring& out_path) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, L"--dump") : nullptr;
    if (pos == nullptr) return false;
    pos += 6;
    while (*pos == L' ' || *pos == L'\t') ++pos;
    if (*pos == L'\0') return false;
    if (*pos == L'"') {
        ++pos;
        const wchar_t* end = wcschr(pos, L'"');
        if (end == nullptr) return false;
        out_path.assign(pos, end);
    } else {
        const wchar_t* end = pos;
        while (*end != L'\0' && *end != L' ' && *end != L'\t') ++end;
        out_path.assign(pos, end);
    }
    return !out_path.empty();
}

static bool ParseIndicatorList(std::wstring& out_list) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, L"--indicators") : nullptr;
    if (pos == nullptr) return false;
    pos += 12;
    while (*pos == L' ' || *pos == L'\t') ++pos;
    if (*pos == L'\0') return false;
    const wchar_t* end = pos;
    while (*end != L'\0' && *end != L' ' && *end != L'\t') ++end;
    out_list.assign(pos, end);
    return !out_list.empty();
}

static bool ParseKeys(std::wstring& out_keys) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, L"--keys") : nullptr;
    if (pos == nullptr) return false;
    pos += 6;
    while (*pos == L' ' || *pos == L'\t') ++pos;
    if (*pos == L'\0') return false;
    const wchar_t* end = pos;
    while (*end != L'\0' && *end != L' ' && *end != L'\t') ++end;
    out_keys.assign(pos, end);
    return !out_keys.empty();
}

static bool ParsePaletteText(std::wstring& out_text) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, L"--palette") : nullptr;
    if (pos == nullptr) return false;
    pos += 9;
    while (*pos == L' ' || *pos == L'\t') ++pos;
    if (*pos == L'\0') return false;
    const wchar_t* end = pos;
    while (*end != L'\0' && *end != L' ' && *end != L'\t') ++end;
    out_text.assign(pos, end);
    return !out_text.empty();
}

static int DumpFrame(const std::wstring& png_path) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    Renderer offscreen;
    g_renderer = &offscreen;

    if (!offscreen.InitOffscreen((UINT)g_clientW, (UINT)g_clientH)) {
        g_renderer = &g_window_renderer;
        CoUninitialize();
        return 2;
    }

    offscreen.Begin();
    DrawChart();
    offscreen.End();

    const bool png_ok = offscreen.SaveToPng(png_path.c_str());
    std::wstring raw_path = png_path + L".raw";
    const bool raw_ok = offscreen.SaveRawBgra(raw_path.c_str());

    offscreen.Shutdown();
    g_renderer = &g_window_renderer;
    CoUninitialize();
    return (png_ok && raw_ok) ? 0 : 3;
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    std::wstring dump_path;
    std::wstring indicator_list;
    std::wstring palette_text;
    std::wstring keys;
    const bool dump_mode = ParseDumpPath(dump_path);
    const bool has_indicators = ParseIndicatorList(indicator_list);
    const bool has_palette = ParsePaletteText(palette_text);
    const bool has_keys = ParseKeys(keys);

    std::string csvPath = GetExeDir() + "\\data\\sh000001_daily.csv";
    if (!LoadBaostockCsv(csvPath, g_bars)) {
        GenerateFakeData(500);
        if (!dump_mode)
            MessageBoxA(nullptr, ("CSV load failed: " + csvPath).c_str(), "Data", MB_ICONWARNING);
    }

    // 默认：主图叠加 MA，子图 [VOL]
    g_overlay.catalog = indicator_catalog::FindByCode(L"MA");
    {
        ActiveIndicator vol;
        vol.catalog = indicator_catalog::FindByCode(L"VOL");
        g_sub_panes.push_back(std::move(vol));
    }

    // 初始化各指标默认参数（跨激活保持；键盘精灵也用它）
    const int nParam = indicator_catalog::Count();
    g_indicator_params.assign((size_t)nParam, {});
    for (int i = 0; i < nParam; ++i) {
        const auto schema = indicator_catalog::ParamSchema(i);
        for (const auto& s : schema) g_indicator_params[(size_t)i].push_back(s.def);
    }

    UpdateIndicators();
    if (has_indicators) ApplyIndicatorList(indicator_list);
    PrepareView();

    // 参数面板默认聚焦当前主图指标（MA）
    g_param_panel_catalog = (g_overlay.catalog >= 0) ? g_overlay.catalog
                           : (g_sub_panes.empty() ? -1 : g_sub_panes[0].catalog);

    if (has_keys) {                       // 自动化验证：按真实键盘路径回放按键
        for (wchar_t ch : keys) HandleCommandChar(ch);
        HandleCommandChar(L'\r');         // 回车确认
    }

    if (has_palette) {                    // 仅用于截图/演示：预置键盘精灵的输入内容
        PaletteOpen();
        for (wchar_t ch : palette_text) g_palette_text.push_back((wchar_t)std::towupper(ch));
        PaletteRefresh();
    }

    if (dump_mode) return DumpFrame(dump_path);

    const wchar_t* cls = L"KLineChartWnd";
    WNDCLASS wc{};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = cls;
    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(0, cls, L"KLine Engine (Route B / Direct2D + 键盘精灵)",
                               WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                               1280, 720, nullptr, nullptr, hInst, nullptr);
    if (!hwnd) return 1;

    if (!g_renderer->Init(hwnd)) {
        MessageBox(hwnd, L"Direct2D 初始化失败", L"Error", MB_ICONERROR);
        return 1;
    }

    g_hwnd = hwnd;
    UpdateWindowTitle();

    // 菜单栏：数据 / 指标 / AI模型
    HMENU hMenu = CreateMenu();
    HMENU hData = CreatePopupMenu();
    AppendMenuW(hData, MF_STRING, kIdReloadData, L"重新加载数据");
    AppendMenuW(hData, MF_STRING, kIdExportPng, L"导出PNG");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hData, L"数据");

    HMENU hInd = CreatePopupMenu();
    const int nInd = indicator_catalog::Count();
    for (int i = 0; i < nInd; ++i) {
        const indicator_catalog::Entry& e = indicator_catalog::At(i);
        std::wstring label = std::wstring(e.code) + L"  " + e.name;
        AppendMenuW(hInd, MF_STRING, kIdIndicatorBase + i, label.c_str());
    }
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hInd, L"指标");

    HMENU hAi = CreatePopupMenu();
    AppendMenuW(hAi, MF_STRING | MF_DISABLED | MF_GRAYED, 0, L"（敬请期待）");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hAi, L"AI模型");

    SetMenu(hwnd, hMenu);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    g_renderer->Shutdown();
    return 0;
}
