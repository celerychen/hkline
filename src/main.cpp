// 路线 B 骨架主程序：Win32 + Direct2D
// 功能：本地 CSV(K线) -> 指标(MA/MACD/VOL) -> 多 pane 渲染 -> 滚轮缩放/拖拽平移/十字光标
#include <windows.h>
#include <windowsx.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <deque>
#include <string>
#include <vector>
#include <algorithm>
#include "KLineData.h"
#include "ChartView.h"
#include "Renderer.h"
#include "LocalDataLoader.h"
#include "DrawCommand.h"
#include "formula/Formula.h"
#include "formula/DrawFunctions.h"

static Renderer             g_window_renderer;
static Renderer*            g_renderer = &g_window_renderer;
static ChartView            g_view;
static KLineSeries          g_bars;

// 指标统一走 formula 库（P1/P2），不再直接用 indicator::
static formula::FnCtx       g_fn_ctx;
static std::vector<float>   g_ma5, g_ma10, g_ma20;
static std::vector<float>   g_dif, g_dea, g_macd_bar;
static formula::Series      g_volume_series;  // 成交量（BarV 指令 + STICKLINE 共用）
static std::vector<uint8_t> g_vol_up;         // 成交量柱取色：1 → 涨色
static std::vector<uint8_t> g_macd_pos;       // MACD 柱取色：1 → 正（涨色）
static formula::Series      g_vol_spike;      // 放量条件序列（V > 2×MA(V,20)）

static int g_clientW = 1280;
static int g_clientH = 720;

struct PaneRect { float top, bottom; };
static PaneRect g_mainPane, g_volPane, g_macdPane;

static bool g_dragging  = false;
static int  g_dragLastX = 0;

// 右侧价格轴 / 底部时间轴占位
static const float kAxisRight  = 64.f;
static const float kAxisBottom = 20.f;

// 右键框选缩放状态
static bool g_selDragging = false;
static int  g_selStartX = 0, g_selStartY = 0;
static int  g_selCurX   = 0, g_selCurY   = 0;

static D2D1_COLOR_F Col(unsigned r, unsigned g, unsigned b, float a = 1.f) {
    return D2D1::ColorF(r / 255.f, g / 255.f, b / 255.f, a);
}

// 中国习惯：涨红跌绿
static const D2D1_COLOR_F kBg    = Col(18, 20, 26);
static const D2D1_COLOR_F kGrid  = Col(40, 44, 54);
static const D2D1_COLOR_F kUp    = Col(230, 60, 60);
static const D2D1_COLOR_F kDown  = Col(0, 180, 120);
static const D2D1_COLOR_F kText  = Col(200, 205, 215);
static const D2D1_COLOR_F kCross = Col(150, 150, 160);
static const D2D1_COLOR_F kMa5   = Col(255, 220, 120);
static const D2D1_COLOR_F kMa10  = Col(120, 200, 255);
static const D2D1_COLOR_F kMa20  = Col(220, 130, 255);
static const D2D1_COLOR_F kGold  = Col(255, 200, 40);    // 叠加层用的金色（对应 TD 的 COLORGOLD）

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

// 走注册表调用 MA：验证「按名字取函数 + 统一签名」这条入口可用
static std::vector<float> CalcMaByRegistry(int period) {
    formula::Series close_series;
    close_series.Alloc(g_fn_ctx.n);
    for (int i = 0; i < g_fn_ctx.n; ++i) close_series[i] = g_fn_ctx.Close(i);

    formula::Series result;
    result.Alloc(g_fn_ctx.n);

    const formula::FnEntry* entry = formula::Lookup("MA");
    if (entry == nullptr || g_fn_ctx.n <= 0) return result.v;

    formula::Arg args[2] = { formula::Arg::S(&close_series), formula::Arg::C((float)period) };
    entry->impl(g_fn_ctx, args, 2, result.v.data(), g_fn_ctx.n);
    return result.v;
}

static void UpdateIndicators() {
    g_fn_ctx = formula::FnCtx{ &g_bars, (int)g_bars.size() };
    if (g_fn_ctx.n <= 0) return;

    g_ma5  = CalcMaByRegistry(5);
    g_ma10 = CalcMaByRegistry(10);
    g_ma20 = CalcMaByRegistry(20);

    const formula::ind::MACDResult macd = formula::ind::CalcMACD(g_fn_ctx, 12.f, 26.f, 9.f);
    g_dif      = macd.dif.v;
    g_dea      = macd.dea.v;
    g_macd_bar = macd.bar.v;

    // 序列化成交量与「语义取色」掩码（每根一个字节，供 BarV 指令直接选择 涨色/跌色）
    g_volume_series.Alloc(g_fn_ctx.n);
    g_vol_up.resize(g_bars.size());
    g_macd_pos.resize(g_macd_bar.size());
    for (size_t i = 0; i < g_bars.size(); ++i) {
        g_volume_series[(int)i] = g_bars[i].volume;
        g_vol_up[i]  = (g_bars[i].close >= g_bars[i].open) ? 1 : 0;
    }
    for (size_t i = 0; i < g_macd_bar.size(); ++i)
        g_macd_pos[i] = (g_macd_bar[i] >= 0.f) ? 1 : 0;

    // 公式层条件：V > 1.1 × MA(V,20)  → 放量柱（演示 STICKLINE 叠加层）
    formula::Series volume_ma;
    volume_ma.Alloc(g_fn_ctx.n);
    formula::Arg ma_args[2] = { formula::Arg::S(&g_volume_series), formula::Arg::C(20.f) };
    formula::ma::MA(g_fn_ctx, ma_args, 2, volume_ma.v.data(), g_fn_ctx.n);

    g_vol_spike.Alloc(g_fn_ctx.n);
    for (int i = 0; i < g_fn_ctx.n; ++i) {
        const float average = volume_ma[i];
        g_vol_spike[i] = (IsValid(average) && g_volume_series[i] > average * 1.1f) ? 1.f : 0.f;
    }
}

// 视图初始化（窗口模式与离屏 dump 模式共用，保证两者构图一致）
static void LayoutPanes(int w, int h);   // 定义在后面

static void PrepareView() {
    g_view.SetData(&g_bars);
    g_view.SetViewport(g_clientW, g_clientH);
    LayoutPanes(g_clientW, g_clientH);
    g_view.ShowLastBars(120);
    g_view.RecalcPriceRange();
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

// 三 pane 布局：主图(K线) / VOL / MACD
static void LayoutPanes(int w, int h) {
    const float gap = 4.f;
    const float plot_w  = (float)w - kAxisRight;
    const float usable  = (float)h - kAxisBottom;

    g_mainPane.top    = 0.f;
    g_mainPane.bottom = usable * 0.56f;
    g_volPane.top     = g_mainPane.bottom + gap;
    g_volPane.bottom  = usable * 0.72f;
    g_macdPane.top    = g_volPane.bottom + gap;
    g_macdPane.bottom = usable - gap;

    g_view.SetPlotRect(0.f, g_mainPane.top, plot_w, g_mainPane.bottom);
}

// ============================================================
// 绘图指令构建（中间层）
// 所有绘制都表达成 DrawCommand，由 drawcmd::Execute 回放；
// 渲染层只提供图元原语（FillRect / DrawLine / DrawKLine / Text）。
// ============================================================
static drawcmd::PaneMapping g_pane_map[3];   // 0=主图  1=VOL  2=MACD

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

// 折线指令（一条指令管一整个序列）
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

// 竖柱指令（bar_width 为像素宽，baseline 为基准值）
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

    // ---- pane 映射 ----
    // 主图：数值轴走 ChartView（与缩放/价格轴同源）
    g_pane_map[0] = drawcmd::PaneMapping{};
    g_pane_map[0].x_origin    = g_view.IndexToX(0.f);
    g_pane_map[0].bar_spacing = bar_w;
    g_pane_map[0].top         = g_mainPane.top;
    g_pane_map[0].bottom      = g_mainPane.bottom;
    g_pane_map[0].vmin        = g_view.PriceMin();
    g_pane_map[0].vmax        = g_view.PriceMax();
    g_pane_map[0].view        = &g_view;

    // VOL：量程固定从 0 起
    float max_volume = 1.f;
    for (int i = first; i <= last; ++i)
        max_volume = std::max(max_volume, g_bars[i].volume);

    g_pane_map[1] = drawcmd::PaneMapping{};
    g_pane_map[1].x_origin    = g_view.IndexToX(0.f);
    g_pane_map[1].bar_spacing = bar_w;
    g_pane_map[1].top         = g_volPane.top;
    g_pane_map[1].bottom      = g_volPane.bottom;
    g_pane_map[1].vmin        = 0.f;
    g_pane_map[1].vmax        = max_volume;

    // MACD：量程含 0
    float macd_min = 0.f;
    float macd_max = 0.f;
    for (int i = first; i <= last; ++i) {
        if (i >= (int)g_macd_bar.size()) continue;
        macd_min = std::min(std::min(macd_min, g_dif[i]), std::min(g_dea[i], g_macd_bar[i]));
        macd_max = std::max(std::max(macd_max, g_dif[i]), std::max(g_dea[i], g_macd_bar[i]));
    }
    if (macd_max <= macd_min) { macd_min = -1.f; macd_max = 1.f; }

    g_pane_map[2] = drawcmd::PaneMapping{};
    g_pane_map[2].x_origin    = g_view.IndexToX(0.f);
    g_pane_map[2].bar_spacing = bar_w;
    g_pane_map[2].top         = g_macdPane.top;
    g_pane_map[2].bottom      = g_macdPane.bottom;
    g_pane_map[2].vmin        = macd_min;
    g_pane_map[2].vmax        = macd_max;

    // ---- 主图网格 + 右侧价格刻度 ----
    for (int i = 0; i <= 4; ++i) {
        const float y = g_mainPane.top + (g_mainPane.bottom - g_mainPane.top) * (float)i / 4.f;
        commands.push_back(MakeLineSeg(0, y, w - kAxisRight, y, kGrid, drawcmd::Z_GRID));

        wchar_t buffer[32];
        swprintf_s(buffer, L"%.2f", g_view.YToPrice(y));
        text_pool.emplace_back(buffer);
        commands.push_back(MakeText(w - kAxisRight + 4.f, y - 7.f, text_pool.back().c_str(),
                                    kText, drawcmd::Z_GRID));
    }
    commands.push_back(MakeLineSeg(w - kAxisRight, 0, w - kAxisRight, h - kAxisBottom,
                                   kGrid, drawcmd::Z_GRID));

    // ---- 主图：K 线 + MA（对应通达信 IntersectClipRect + DrawAll）----
    commands.push_back(MakeClip(0, g_mainPane.top, w, g_mainPane.bottom));
    {
        drawcmd::DrawCommand candle;
        candle.prim = drawcmd::Prim::KLine;
        candle.pane = 0;
        candle.z    = drawcmd::Z_KLINE;
        candle.values.bars = &g_bars;
        candle.values.count = (int)g_bars.size();
        candle.style.bar_width = draw_w;
        candle.style.color  = kUp;
        candle.style.color2 = kDown;
        candle.style.hollow = true;
        commands.push_back(candle);
    }
    commands.push_back(MakeLineSeries(0, g_ma5,  kMa5));
    commands.push_back(MakeLineSeries(0, g_ma10, kMa10));
    commands.push_back(MakeLineSeries(0, g_ma20, kMa20));
    commands.push_back(MakeClipPop());

    // ---- VOL 子图 ----
    commands.push_back(MakeClip(0, g_volPane.top, w, g_volPane.bottom));
    commands.push_back(MakeBarSeries(1, g_volume_series.v.empty() ? nullptr : g_volume_series.v.data(),
                                    g_volume_series.Size(),
                                    g_vol_up.empty() ? nullptr : g_vol_up.data(),
                                    draw_w, kUp, kDown, 0.f, 0.f));
    text_pool.emplace_back(L"VOL");
    commands.push_back(MakeText(4, g_volPane.top + 1, text_pool.back().c_str(),
                                kText, drawcmd::Z_OVERLAY));

    // ---- 公式层叠加演示：STICKLINE 画「放量柱」（对应通达信「涨停金色柱」同款机制）----
    // 一条指令 = 条件(放量) + 图元(柱) + 几何(0..volume) + 样式(金色实心) + z(Z_OVERLAY)
    // 引擎本身完全不知道"放量"这个概念 —— 效果完全由指令表达
    {
        const formula::drawfn::DrawFnEntry* stickline = formula::drawfn::LookupDraw("STICKLINE");
        if (stickline != nullptr && g_volume_series.Size() > 0) {
            formula::drawfn::DrawArgs args;
            args.fn      = &g_fn_ctx;
            args.pane    = 1;
            args.z       = drawcmd::Z_OVERLAY;
            args.color   = kGold;
            args.mask_scratch  = &mask_scratch;
            args.float_scratch = &float_scratch;

            formula::Arg call_args[5] = {
                formula::Arg::S(&g_vol_spike),          // COND  = 放量
                formula::Arg::C(0.f),                  // PRICE1 = 0（柱底）
                formula::Arg::S(&g_volume_series),     // PRICE2 = volume（柱顶）
                formula::Arg::C(6.f),                 // WIDTH  = 6/10 间距
                formula::Arg::C(0.f),                 // EMPTY  = 0 实心
            };
            stickline->emit(args, call_args, 5, commands);
        }
    }
    commands.push_back(MakeClipPop());

    // ---- MACD 子图 ----
    commands.push_back(MakeClip(0, g_macdPane.top, w, g_macdPane.bottom));
    {
        const float y_zero = g_pane_map[2].ValueToY(0.f);
        commands.push_back(MakeLineSeg(0, y_zero, w, y_zero, kGrid, drawcmd::Z_GRID));
        commands.push_back(MakeBarSeries(2, g_macd_bar.data(), (int)g_macd_bar.size(),
                                        g_macd_pos.empty() ? nullptr : g_macd_pos.data(),
                                        draw_w, kUp, kDown, 0.f, 1.f));
    }
    commands.push_back(MakeLineSeries(2, g_dif, kMa5));
    commands.push_back(MakeLineSeries(2, g_dea, kMa10));
    text_pool.emplace_back(L"MACD(12,26,9)  DIF/DEA");
    commands.push_back(MakeText(4, g_macdPane.top + 1, text_pool.back().c_str(),
                                kText, drawcmd::Z_OVERLAY));
    commands.push_back(MakeClipPop());

    // ---- pane 分隔线 ----
    commands.push_back(MakeLineSeg(0, g_volPane.top - 2.f, w - kAxisRight,
                                   g_volPane.top - 2.f, kGrid, drawcmd::Z_GRID));
    commands.push_back(MakeLineSeg(0, g_macdPane.top - 2.f, w - kAxisRight,
                                   g_macdPane.top - 2.f, kGrid, drawcmd::Z_GRID));

    // ---- 底部时间轴 ----
    {
        const float plot_w = w - kAxisRight;
        int step = std::max(1, (int)std::ceil(96.f / (bar_w > 1.f ? bar_w : 1.f)));
        int index = (first / step) * step;
        if (index < first) index += step;
        const float text_y = (float)g_clientH - kAxisBottom + 2.f;
        for (; index <= last; index += step) {
            const float x = g_view.IndexToX((float)index);
            if (x < 0.f || x > plot_w) continue;
            commands.push_back(MakeLineSeg(x, g_macdPane.bottom, x, g_macdPane.bottom + 3.f,
                                           kGrid, drawcmd::Z_GRID));
            wchar_t buffer[32];
            FormatDate(g_bars[index].time, buffer, 32);
            text_pool.emplace_back(buffer);
            commands.push_back(MakeText(x - 34.f, text_y, text_pool.back().c_str(),
                                        kText, drawcmd::Z_OVERLAY));
        }
    }

    // ---- 十字光标（垂直线贯穿全部 pane）----
    if (g_view.HasCrosshair()) {
        const float cross_x = g_view.CrossX();
        const float cross_y = g_view.CrossY();
        commands.push_back(MakeLineSeg(cross_x, 0, cross_x, h, kCross, drawcmd::Z_CURSOR));
        if (cross_y >= g_mainPane.top && cross_y <= g_mainPane.bottom)
            commands.push_back(MakeLineSeg(0, cross_y, w, cross_y, kCross, drawcmd::Z_CURSOR));

        const int index = g_view.CrossIndex();
        if (index >= 0 && index < (int)g_bars.size()) {
            const Bar& bar = g_bars[(size_t)index];
            wchar_t buffer[256];
            swprintf_s(buffer, L"Date %lld   O %.2f   H %.2f   L %.2f   C %.2f   V %.0f",
                       (long long)bar.time, bar.open, bar.high, bar.low, bar.close, bar.volume);
            text_pool.emplace_back(buffer);
            commands.push_back(MakeText(8, 22, text_pool.back().c_str(), kText, drawcmd::Z_CURSOR));
        }
    }

    // ---- 框选矩形 ----
    if (g_selDragging) {
        const float x1 = (float)((g_selStartX < g_selCurX) ? g_selStartX : g_selCurX);
        const float x2 = (float)((g_selStartX < g_selCurX) ? g_selCurX : g_selStartX);
        const float y1 = (float)((g_selStartY < g_selCurY) ? g_selStartY : g_selCurY);
        const float y2 = (float)((g_selStartY < g_selCurY) ? g_selCurY : g_selStartY);
        commands.push_back(MakeFillRect(x1, y1, x2, y2, Col(100, 160, 255, 0.18f),
                                        drawcmd::Z_OVERLAY));
        commands.push_back(MakeStrokeRect(x1, y1, x2, y2, Col(120, 180, 255, 0.9f), 1.f,
                                         drawcmd::Z_OVERLAY));
    }

    // ---- 状态行 ----
    {
        wchar_t buffer[240];
        swprintf_s(buffer, L"bars=%zu  visible=[%d..%d]  barWidth=%.1f   "
                           L"滚轮=缩放  左拖=平移  右拖=框选缩放",
                   g_bars.size(), first, last, bar_w);
        text_pool.emplace_back(buffer);
        commands.push_back(MakeText(8, 4.f, text_pool.back().c_str(), kText,
                                    drawcmd::Z_OVERLAY));
    }
}

static void DrawChart() {
    std::vector<drawcmd::DrawCommand> commands;
    commands.reserve(160);
    std::deque<std::wstring> text_pool;      // 指令里的 text 指针指向这里（deque 引用稳定）
    // 绘图函数产出的掩码/常量序列（生命周期必须覆盖 Execute）
    std::vector<std::vector<uint8_t>> mask_scratch;
    std::vector<std::vector<float>>   float_scratch;

    BuildFrame(commands, text_pool, mask_scratch, float_scratch);
    drawcmd::Execute(*g_renderer, commands, g_pane_map, 3,
                     g_view.FirstVisibleIndex(), g_view.LastVisibleIndex());
}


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
        g_dragLastX = GET_X_LPARAM(lp);
        SetCapture(hwnd);
        return 0;

    case WM_LBUTTONUP:
        g_dragging = false;
        ReleaseCapture();
        return 0;

    case WM_RBUTTONDOWN:
        g_selDragging = true;
        g_selStartX = g_selCurX = GET_X_LPARAM(lp);
        g_selStartY = g_selCurY = GET_Y_LPARAM(lp);
        SetCapture(hwnd);
        return 0;

    case WM_RBUTTONUP:
        if (g_selDragging) {
            g_selDragging = false;
            int x1 = g_selStartX;
            int x2 = g_selCurX;
            int dxSel = x2 - x1;
            if (dxSel > 8 || dxSel < -8) {
                float i0 = g_view.XToIndex((float)((x1 < x2) ? x1 : x2));
                float i1 = g_view.XToIndex((float)((x1 < x2) ? x2 : x1));
                g_view.ZoomToIndexRange(i0, i1);
            }
            ReleaseCapture();
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lp);
        int y = GET_Y_LPARAM(lp);
        if (g_selDragging) {
            g_selCurX = x;
            g_selCurY = y;
        } else if (g_dragging) {
            int dx = x - g_dragLastX;
            g_dragLastX = x;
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

// 命令行里找 --dump <png路径>
static bool ParseDumpPath(std::wstring& out_path) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, L"--dump") : nullptr;
    if (pos == nullptr) return false;
    pos += 6;                                        // 跳过 "--dump"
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

// 离屏渲染一帧并导出 PNG + RAW（用于截图与改动前后逐像素回归）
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
    const bool dump_mode = ParseDumpPath(dump_path);

    std::string csvPath = GetExeDir() + "\\data\\sh000001_daily.csv";
    if (!LoadBaostockCsv(csvPath, g_bars)) {
        GenerateFakeData(500);
        if (!dump_mode)
            MessageBoxA(nullptr, ("CSV load failed: " + csvPath).c_str(), "Data", MB_ICONWARNING);
    }
    UpdateIndicators();
    PrepareView();

    if (dump_mode) return DumpFrame(dump_path);

    const wchar_t* cls = L"KLineChartWnd";
    WNDCLASS wc{};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = cls;
    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(0, cls, L"KLine Engine (Route B / Direct2D + 3 Panes)",
                               WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                               1280, 720, nullptr, nullptr, hInst, nullptr);
    if (!hwnd) return 1;

    if (!g_renderer->Init(hwnd)) {
        MessageBox(hwnd, L"Direct2D 初始化失败", L"Error", MB_ICONERROR);
        return 1;
    }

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
