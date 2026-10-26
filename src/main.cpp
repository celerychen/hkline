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
static formula::Series      g_volume_series;   // 成交量（STICKLINE 演示用）
static formula::Series      g_vol_spike;       // 放量条件序列（V > 1.1×MA(V,20)）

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
static void RebuildIndicator(ActiveIndicator& target) {
    target.result = indicator_catalog::Result{};
    target.bar_colors.clear();
    if (target.catalog < 0 || g_fn_ctx.n <= 0) return;

    indicator_catalog::Result result;
    if (!indicator_catalog::Build(target.catalog, g_fn_ctx, result)) return;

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
    RebuildIndicator(g_overlay);
    for (ActiveIndicator& sub : g_sub_panes) RebuildIndicator(sub);
}

static void UpdateIndicators() {
    g_fn_ctx = formula::FnCtx{ &g_bars, (int)g_bars.size() };
    if (g_fn_ctx.n <= 0) return;

    // 成交量 + 放量条件（STICKLINE 叠加演示用）
    g_volume_series.Alloc(g_fn_ctx.n);
    for (int i = 0; i < g_fn_ctx.n; ++i) g_volume_series[i] = g_fn_ctx.Volume(i);

    formula::Series volume_ma;
    volume_ma.Alloc(g_fn_ctx.n);
    formula::Arg ma_args[2] = { formula::Arg::S(&g_volume_series), formula::Arg::C(20.f) };
    formula::ma::MA(g_fn_ctx, ma_args, 2, volume_ma.v.data(), g_fn_ctx.n);

    g_vol_spike.Alloc(g_fn_ctx.n);
    for (int i = 0; i < g_fn_ctx.n; ++i) {
        const float average = volume_ma[i];
        g_vol_spike[i] = (IsValid(average) && g_volume_series[i] > average * 1.1f) ? 1.f : 0.f;
    }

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

    g_main_pane.top    = 0.f;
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
}

// ============================================================
// 指标激活（键盘精灵确认 / 命令行参数）
// ============================================================
static void ActivateIndicator(int catalog_index) {
    if (catalog_index < 0 || catalog_index >= indicator_catalog::Count()) return;

    const indicator_catalog::Entry& entry = indicator_catalog::At(catalog_index);
    if (entry.placement == indicator_catalog::Placement::MainOverlay) {
        // 主图叠加：再敲一次同一个 → 取消
        g_overlay.catalog = (g_overlay.catalog == catalog_index) ? -1 : catalog_index;
        RebuildIndicator(g_overlay);
    } else {
        // 子图：已存在 → 关掉；否则追加（最多 3 个，超出挤掉最早的一个）
        bool removed = false;
        for (size_t i = 0; i < g_sub_panes.size(); ++i) {
            if (g_sub_panes[i].catalog == catalog_index) {
                g_sub_panes.erase(g_sub_panes.begin() + (ptrdiff_t)i);
                removed = true;
                break;
            }
        }
        if (!removed) {
            if ((int)g_sub_panes.size() >= 3) g_sub_panes.erase(g_sub_panes.begin());
            ActiveIndicator item;
            item.catalog = catalog_index;
            g_sub_panes.push_back(std::move(item));
            RebuildIndicator(g_sub_panes.back());
        }
    }

    LayoutPanes(g_clientW, g_clientH);
    g_view.RecalcPriceRange();
    UpdateWindowTitle();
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

        // 成交量子图上演示 STICKLINE 叠加（"涨停金色柱"同款机制）
        if (item.catalog == indicator_catalog::FindByCode(L"VOL")) {
            const formula::drawfn::DrawFnEntry* stickline = formula::drawfn::LookupDraw("STICKLINE");
            if (stickline != nullptr && g_volume_series.Size() > 0) {
                formula::drawfn::DrawArgs args;
                args.fn      = &g_fn_ctx;
                args.pane    = pane;
                args.z       = drawcmd::Z_OVERLAY;
                args.color   = kGold;
                args.mask_scratch  = &mask_scratch;
                args.float_scratch = &float_scratch;

                formula::Arg call_args[5] = {
                    formula::Arg::S(&g_vol_spike),       // COND
                    formula::Arg::C(0.f),                // PRICE1 = 0
                    formula::Arg::S(&g_volume_series),   // PRICE2 = volume
                    formula::Arg::C(6.f),                // WIDTH
                    formula::Arg::C(0.f),                // EMPTY = 实心
                };
                stickline->emit(args, call_args, 5, commands);
            }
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
            commands.push_back(MakeText(8, 58.f, text_pool.back().c_str(), kText, drawcmd::Z_CURSOR));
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

    // ---- 左上角信息（分行，避免折行压字）----
    {
        wchar_t buffer[160];
        swprintf_s(buffer, L"bars=%zu  visible=[%d..%d]  barWidth=%.1f",
                   g_bars.size(), first, last, bar_w);
        text_pool.emplace_back(buffer);
        commands.push_back(MakeText(8, 4.f, text_pool.back().c_str(), kText,
                                    drawcmd::Z_OVERLAY));
    }
    {
        text_pool.emplace_back(L"输入指标名切换(如 KDJ)   滚轮=缩放   左拖=平移   右拖=框选");
        commands.push_back(MakeText(8, 22.f, text_pool.back().c_str(), kText,
                                    drawcmd::Z_OVERLAY));
    }
    // 主图叠加指标的标题
    if (g_overlay.catalog >= 0 && !g_overlay.result.title.empty()) {
        text_pool.push_back(L"主图: " + g_overlay.result.title);
        commands.push_back(MakeText(8, 40.f, text_pool.back().c_str(), kGold,
                                    drawcmd::Z_OVERLAY));
    }

    // ---- 键盘命令面板（键盘精灵）----
    if (g_palette_active) {
        const float panel_x = 8.f;
        const float panel_y = 78.f;
        const float row_h   = 20.f;
        const int   max_rows = 8;
        const int   row_count = std::min((int)g_palette_matches.size(), max_rows);
        const float panel_w = 320.f;
        const float panel_h = row_h * (float)(row_count + 1) + 8.f;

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
    case WM_SIZE:
        g_clientW = LOWORD(lp);
        g_clientH = HIWORD(lp);
        g_renderer->Resize((UINT)g_clientW, (UINT)g_clientH);
        g_view.SetViewport(g_clientW, g_clientH);
        LayoutPanes(g_clientW, g_clientH);
        g_view.RecalcPriceRange();
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_CHAR: {
        HandleCommandChar((wchar_t)wp);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_KEYDOWN: {
        if (g_palette_active) {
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

    case WM_LBUTTONDOWN:
        g_dragging = true;
        g_drag_last_x = GET_X_LPARAM(lp);
        SetCapture(hwnd);
        return 0;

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
        } else {
            g_view.SetCrosshair((float)x, (float)y);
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

    UpdateIndicators();
    if (has_indicators) ApplyIndicatorList(indicator_list);
    PrepareView();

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
