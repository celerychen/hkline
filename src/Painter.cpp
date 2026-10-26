#include "Painter.h"
#include "formula/DrawFunctions.h"
#include <cmath>
#include <cstdio>
#include <cwctype>
#include <algorithm>

namespace painter {

// ============================================================
// 绘图指令构造（中间层）
// ============================================================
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
// 工具栏按钮布局（绘制与命中共用，避免状态不同步）
// ============================================================
std::vector<ToolbarButton> ComputeToolbar(AppState& state, float /*w*/) {
    std::vector<ToolbarButton> out;
    const float bw = 60.f, gap = 2.f, pad = 4.f;
    float x = pad;
    for (int i = 0; i < AppState::kPeriodCount; ++i) {
        ToolbarButton b; b.x0 = x; b.x1 = x + bw; b.id = i; b.label = AppState::kPeriodLabels[i];
        out.push_back(b); x += bw + gap;
    }
    return out;
}

// ============================================================
// 参数面板布局（左下角，贴时间轴上方；与键盘精灵右下角错开）
// ============================================================
ParamPanelLayout ComputeParamPanel(AppState& state) {
    ParamPanelLayout L;
    if (state.param_panel_catalog < 0) return L;

    const int   catalog = state.param_panel_catalog;
    const auto  schema  = indicator_catalog::ParamSchema(catalog);
    const float h = (float)state.client_h;

    // 条数以用户当前参数个数为准（MA/EMA/VOL 可增删均线条数）
    const auto& params = state.indicator_params[(size_t)catalog];
    const size_t row_count = params.empty() ? schema.size() : params.size();

    const bool  editable = indicator_catalog::ParamCountEditable(catalog);
    const bool  has_add  = editable && ((int)row_count < indicator_catalog::ParamMaxCount(catalog));

    const float pw      = 240.f;
    const float title_h = 20.f;
    const float row_h   = 22.f;
    const float pad     = 6.f;
    const float ph      = title_h + pad
                        + ((row_count > 0) ? (float)row_count * row_h : 20.f)
                        + (has_add ? (row_h + 2.f) : 0.f) + pad;

    // 位置：默认左下角（贴时间轴上方）；用户拖动过后用其放置的位置，并夹在窗体内
    float px = 8.f;
    float py = h - AppState::kAxisBottom - 6.f - ph;
    if (state.param_panel_moved) {
        px = state.param_panel_x;
        py = state.param_panel_y;
        const float max_x = (float)state.client_w - pw;
        const float max_y = (float)state.client_h - AppState::kAxisBottom - ph;
        if (px < 0.f) px = 0.f;
        if (max_x >= 0.f && px > max_x) px = max_x;
        if (py < AppState::kTopBand) py = AppState::kTopBand;
        if (max_y >= AppState::kTopBand && py > max_y) py = max_y;
    }

    L.x0 = px;
    L.x1 = px + pw;
    L.y0 = py;
    L.y1 = py + ph;
    L.close_x0 = L.x1 - 18.f;  L.close_y0 = L.y0 + 2.f;
    L.close_x1 = L.x1 - 4.f;   L.close_y1 = L.close_y0 + 16.f;
    // 标题栏当作拖动把手（避开右上角的关闭按钮）
    L.title_x0 = L.x0;               L.title_y0 = L.y0;
    L.title_x1 = L.close_x0 - 2.f;   L.title_y1 = L.y0 + title_h;

    float y = L.y0 + title_h + pad;
    for (size_t i = 0; i < row_count; ++i) {
        ParamRowRects r;
        r.input_x0 = L.x0 + 30.f;  r.input_x1 = L.x0 + 92.f;
        r.input_y0 = y + 1.f;      r.input_y1 = y + 19.f;
        r.has_del  = editable && (row_count > 1);
        r.del_x0   = L.x0 + 140.f; r.del_x1 = L.x0 + 156.f;
        r.del_y0   = y + 2.f;      r.del_y1 = y + 18.f;
        L.rows.push_back(r);

        // +/- 快速微调（保留，输入框用于直接填写）
        L.buttons.push_back(ParamButton{ (int)i, L.x0 + 96.f,  L.x0 + 114.f, y + 2.f, y + 18.f, false });
        L.buttons.push_back(ParamButton{ (int)i, L.x0 + 118.f, L.x0 + 136.f, y + 2.f, y + 18.f, true  });
        y += row_h;
    }

    if (has_add) {
        L.add_x0 = L.x0 + 4.f;  L.add_y0 = y + 2.f;
        L.add_x1 = L.x1 - 4.f;  L.add_y1 = y + 19.f;
        L.has_add = true;
    }

    L.visible = true;
    return L;
}

// ============================================================
// 命中测试：判断点击位置落在哪个指标上（供指标右键菜单使用）
//   * 优先按像素距离命中最近的指标线（阈值 kHitPx）
//   * 未命中任何线则回退到"点击所在 pane 的主指标"
//     （与通达信一致：右键点窗口 = 操作该窗口的指标）
// ============================================================
int HitTestIndicator(AppState& state, float x, float y) {
    if (y < AppState::kTopBand) return -1;                 // 工具栏区域不参与

    const ChartView& view = state.view();
    const int index = (int)std::lround(view.XToIndex(x));
    if (index < 0) return -1;
    if (!state.LockMarketData()) return -1;

    constexpr float kHitPx = 8.f;               // 命中阈值（像素）：仍需点到线上，仅允许小幅误差
    float best_dist = 1e30f;
    int   best_catalog = -1;

    // ---- 主图：遍历所有叠加指标组，取最近的一条线 ----
    if (y >= state.main_pane.top && y <= state.main_pane.bottom) {
        for (const ActiveIndicator& ov : state.overlays) {
            if (ov.catalog < 0) continue;
            for (const std::vector<float>& line : ov.result.lines) {
                if (index >= (int)line.size()) continue;
                const float v = line[(size_t)index];
                if (!IsValid(v)) continue;
                const float d = std::fabs(view.PriceToY(v) - y);
                if (d <= kHitPx && d < best_dist) { best_dist = d; best_catalog = ov.catalog; }
            }
        }
    }

    // ---- 子图：各 pane 有自己的数值映射 ----
    for (size_t s = 0; s < state.sub_panes.size(); ++s) {
        if (y < state.sub_rects[s].top || y > state.sub_rects[s].bottom) continue;
        const ActiveIndicator& item = state.sub_panes[s];
        if (item.catalog < 0) continue;
        if (state.pane_maps.size() <= s + 1) continue;
        const drawcmd::PaneMapping& mapping = state.pane_maps[s + 1];
        for (const std::vector<float>& line : item.result.lines) {
            if (index >= (int)line.size()) continue;
            const float v = line[(size_t)index];
            if (!IsValid(v)) continue;
            const float d = std::fabs(mapping.ValueToY(v) - y);
            if (d <= kHitPx && d < best_dist) { best_dist = d; best_catalog = item.catalog; }
        }
    }

    // 必须点中指标线本身才返回指标（点 K 线或 pane 空白处不弹右键菜单）
    return best_catalog;
}

// ============================================================
// 构建一帧的绘图命令流
// ============================================================
static void BuildFrame(AppState& state, const MarketData& md,
                       std::vector<drawcmd::DrawCommand>& commands,
                       std::deque<std::wstring>& text_pool,
                       std::vector<std::vector<uint8_t>>* mask_scratch,
                       std::vector<std::vector<float>>*   float_scratch) {
    const float w = (float)state.client_w;
    const float h = (float)state.client_h;
    ChartView& view = state.view();

    commands.push_back(MakeFillRect(0, 0, w, h, AppState::kBg, drawcmd::Z_BACKGROUND));

    // ---- 顶部工具栏（周期切换）----
    commands.push_back(MakeFillRect(0, 0, w, AppState::kTopBand, AppState::kToolbar, drawcmd::Z_BACKGROUND));
    {
        const auto tbtns = ComputeToolbar(state, w);
        for (const auto& b : tbtns) {
            const bool  selected = (b.id == state.period);
            const D2D1_COLOR_F bg = selected ? AppState::kPanelSel : AppState::kPanel;
            const D2D1_COLOR_F tx = selected ? AppState::kGold    : AppState::kText;
            commands.push_back(MakeFillRect(b.x0, 4.f, b.x1, AppState::kTopBand - 4.f, bg, drawcmd::Z_CURSOR));
            const float label_w = (float)wcslen(b.label) * 12.f;
            text_pool.push_back(b.label);
            commands.push_back(MakeText(b.x0 + (b.x1 - b.x0 - label_w) * 0.5f,
                                       AppState::kTopBand * 0.5f - 6.f,
                                       text_pool.back().c_str(), tx, drawcmd::Z_CURSOR));
        }
    }
    commands.push_back(MakeLineSeg(0, AppState::kTopBand, w, AppState::kTopBand, AppState::kGrid, drawcmd::Z_BACKGROUND));

    const int first = view.FirstVisibleIndex();
    const int last  = view.LastVisibleIndex();
    if (last < first) return;

    const float bar_w  = view.BarWidth();
    const float draw_w = (bar_w - 1.f > 1.f) ? bar_w - 1.f : 1.f;
    const int   sub_count = (int)state.sub_panes.size();

    // ---- pane 映射 ----
    state.pane_maps.assign((size_t)sub_count + 1, drawcmd::PaneMapping{});

    state.pane_maps[0].x_origin    = view.IndexToX(0.f);
    state.pane_maps[0].bar_spacing = bar_w;
    state.pane_maps[0].top         = state.main_pane.top;
    state.pane_maps[0].bottom      = state.main_pane.bottom;
    state.pane_maps[0].vmin        = view.PriceMin();
    state.pane_maps[0].vmax        = view.PriceMax();
    state.pane_maps[0].view        = &view;

    for (int s = 0; s < sub_count; ++s) {
        float vmin = 0.f;
        float vmax = 1.f;
        ComputeRange(state.sub_panes[(size_t)s].result, first, last, vmin, vmax);

        drawcmd::PaneMapping& mapping = state.pane_maps[(size_t)s + 1];
        mapping.x_origin    = view.IndexToX(0.f);
        mapping.bar_spacing = bar_w;
        mapping.top         = state.sub_rects[(size_t)s].top;
        mapping.bottom      = state.sub_rects[(size_t)s].bottom;
        mapping.vmin        = vmin;
        mapping.vmax        = vmax;
    }

    // ---- 主图网格 + 右侧价格刻度 ----
    for (int i = 0; i <= 4; ++i) {
        const float y = state.main_pane.top + (state.main_pane.bottom - state.main_pane.top) * (float)i / 4.f;
        commands.push_back(MakeLineSeg(0, y, w - AppState::kAxisRight, y, AppState::kGrid, drawcmd::Z_GRID));

        wchar_t buffer[32];
        swprintf_s(buffer, L"%.2f", view.YToPrice(y));
        text_pool.emplace_back(buffer);
        commands.push_back(MakeText(w - AppState::kAxisRight + 4.f, y - 7.f, text_pool.back().c_str(),
                                    AppState::kText, drawcmd::Z_GRID));
    }
    commands.push_back(MakeLineSeg(w - AppState::kAxisRight, 0, w - AppState::kAxisRight, h - AppState::kAxisBottom,
                                   AppState::kGrid, drawcmd::Z_GRID));

    // ---- 主图：K 线 + 叠加指标 ----
    commands.push_back(MakeClip(0, state.main_pane.top, w, state.main_pane.bottom));
    {
        drawcmd::DrawCommand candle;
        candle.prim = drawcmd::Prim::KLine;
        candle.pane = 0;
        candle.z    = drawcmd::Z_KLINE;
        candle.values.bars  = &md.bars;
        candle.values.count = (int)md.bars.size();
        candle.style.bar_width = draw_w;
        candle.style.color  = AppState::kUp;
        candle.style.color2 = AppState::kDown;
        candle.style.hollow = true;
        commands.push_back(candle);
    }
    for (const ActiveIndicator& ov : state.overlays) {     // 主图可叠加多组指标
        for (size_t line = 0; line < ov.result.lines.size(); ++line) {
            commands.push_back(MakeLineSeries(0, ov.result.lines[line], ov.result.colors[line]));
        }
    }
    commands.push_back(MakeClipPop());

    // ---- 子图 ----
    for (int s = 0; s < sub_count; ++s) {
        const ActiveIndicator& item = state.sub_panes[(size_t)s];
        const int pane = s + 1;
        const drawcmd::PaneMapping& mapping = state.pane_maps[(size_t)pane];

        commands.push_back(MakeClip(0, mapping.top, w, mapping.bottom));

        if (item.result.show_zero_line) {
            const float y_zero = mapping.ValueToY(item.result.baseline);
            commands.push_back(MakeLineSeg(0, y_zero, w, y_zero, AppState::kGrid, drawcmd::Z_GRID));
        }

        // 该指标声明用 STICKLINE 绘制：柱画在折线之下（与通达信一致）
        if (item.result.stick.used && mask_scratch != nullptr && float_scratch != nullptr) {
            formula::drawfn::DrawArgs args;
            args.fn           = &md.fn_ctx;
            args.pane         = pane;
            args.z            = drawcmd::Z_SERIES;
            args.color        = item.result.stick.color;
            args.color2       = item.result.stick.color2;
            args.by_sign      = item.result.stick.by_sign;
            args.mask_scratch  = mask_scratch;
            args.float_scratch = float_scratch;

            const formula::Arg call_args[5] = {
                formula::Arg::S(&item.result.stick.cond),
                formula::Arg::S(&item.result.stick.price1),
                formula::Arg::S(&item.result.stick.price2),
                formula::Arg::C(item.result.stick.width),
                formula::Arg::C(item.result.stick.empty ? 1.f : 0.f),
            };
            formula::drawfn::STICKLINE(args, call_args, 5, commands);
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
                                                AppState::kUp, AppState::kDown,
                                                item.result.baseline, 1.f));
            }
        }

        if (!item.result.title.empty()) {
            commands.push_back(MakeText(4, mapping.top + 1.f, item.result.title.c_str(),
                                        AppState::kText, drawcmd::Z_OVERLAY));
        }

        commands.push_back(MakeClipPop());
    }

    // ---- pane 分隔线 ----
    for (int s = 0; s < sub_count; ++s) {
        const float y = state.sub_rects[(size_t)s].top - 2.f;
        commands.push_back(MakeLineSeg(0, y, w - AppState::kAxisRight, y, AppState::kGrid, drawcmd::Z_GRID));
    }

    // ---- 底部时间轴 ----
    {
        const float plot_w = w - AppState::kAxisRight;
        int step = std::max(1, (int)std::ceil(96.f / (bar_w > 1.f ? bar_w : 1.f)));
        int index = (first / step) * step;
        if (index < first) index += step;
        const float text_y = (float)state.client_h - AppState::kAxisBottom + 2.f;
        const float tick_from = (sub_count > 0) ? state.sub_rects.back().bottom : state.main_pane.bottom;
        for (; index <= last; index += step) {
            const float x = view.IndexToX((float)index);
            if (x < 0.f || x > plot_w) continue;
            commands.push_back(MakeLineSeg(x, tick_from, x, tick_from + 3.f, AppState::kGrid, drawcmd::Z_GRID));
            wchar_t buffer[32];
            FormatDate(md.bars[(size_t)index].time, buffer, 32);
            text_pool.emplace_back(buffer);
            commands.push_back(MakeText(x - 34.f, text_y, text_pool.back().c_str(),
                                        AppState::kText, drawcmd::Z_OVERLAY));
        }
    }

    // ---- 十字光标 ----
    if (view.HasCrosshair()) {
        const float cross_x = view.CrossX();
        const float cross_y = view.CrossY();
        commands.push_back(MakeLineSeg(cross_x, 0, cross_x, h, AppState::kCross, drawcmd::Z_CURSOR));
        if (cross_y >= state.main_pane.top && cross_y <= state.main_pane.bottom)
            commands.push_back(MakeLineSeg(0, cross_y, w, cross_y, AppState::kCross, drawcmd::Z_CURSOR));

        const int index = view.CrossIndex();
        if (index >= 0 && index < (int)md.bars.size()) {
            const Bar& bar = md.bars[(size_t)index];
            wchar_t buffer[256];
            swprintf_s(buffer, L"Date %lld   O %.2f   H %.2f   L %.2f   C %.2f   V %.0f",
                       (long long)bar.time, bar.open, bar.high, bar.low, bar.close, bar.volume);
            text_pool.emplace_back(buffer);
            // 移到工具栏右侧空白处（与按钮同高），右对齐，避免遮挡 K 线
            const float date_text_w = (float)wcslen(buffer) * 7.0f;
            float date_x = w - 8.f - date_text_w;
            if (date_x < 568.f) date_x = 568.f;   // 不压到周期按钮
            commands.push_back(MakeText(date_x, AppState::kTopBand * 0.5f - 6.f,
                                       text_pool.back().c_str(), AppState::kText, drawcmd::Z_CURSOR));
        }
    }

    // ---- 框选矩形 ----
    if (state.sel_dragging) {
        const float x1 = (float)((state.sel_start_x < state.sel_cur_x) ? state.sel_start_x : state.sel_cur_x);
        const float x2 = (float)((state.sel_start_x < state.sel_cur_x) ? state.sel_cur_x : state.sel_start_x);
        const float y1 = (float)((state.sel_start_y < state.sel_cur_y) ? state.sel_start_y : state.sel_cur_y);
        const float y2 = (float)((state.sel_start_y < state.sel_cur_y) ? state.sel_cur_y : state.sel_start_y);
        commands.push_back(MakeFillRect(x1, y1, x2, y2, AppState::kSelFill, drawcmd::Z_OVERLAY));
        commands.push_back(MakeStrokeRect(x1, y1, x2, y2, AppState::kSelStroke, 1.f, drawcmd::Z_OVERLAY));
    }

    // ---- 键盘命令面板（键盘精灵）：锚定右下角，贴时间轴上方（与通达信一致）----
    if (state.palette_active) {
        const float row_h   = 20.f;
        const int   max_rows = 8;
        const int   row_count = std::min((int)state.palette_matches.size(), max_rows);
        const float panel_w = 320.f;
        const float panel_h = row_h * (float)(row_count + 1) + 8.f;
        const float panel_x = w - panel_w - 8.f;
        const float panel_y = (h - AppState::kAxisBottom - 6.f) - panel_h;

        commands.push_back(MakeFillRect(panel_x, panel_y, panel_x + panel_w, panel_y + panel_h,
                                        AppState::kPanel, drawcmd::Z_CURSOR));
        commands.push_back(MakeStrokeRect(panel_x, panel_y, panel_x + panel_w, panel_y + panel_h,
                                          AppState::kCross, 1.f, drawcmd::Z_CURSOR));

        // 输入行
        text_pool.push_back(L"> " + state.palette_text + L"_");
        commands.push_back(MakeText(panel_x + 6.f, panel_y + 4.f, text_pool.back().c_str(),
                                    AppState::kGold, drawcmd::Z_CURSOR));

        // 候选列表
        for (int r = 0; r < row_count; ++r) {
            const int catalog_index = state.palette_matches[(size_t)r];
            const indicator_catalog::Entry& entry = indicator_catalog::At(catalog_index);
            const float row_y = panel_y + row_h * (float)(r + 1) + 2.f;

            if (r == state.palette_sel) {
                commands.push_back(MakeFillRect(panel_x + 3.f, row_y - 1.f,
                                                panel_x + panel_w - 3.f, row_y + row_h - 3.f,
                                                AppState::kPanelSel, drawcmd::Z_CURSOR));
            }

            std::wstring row = std::wstring(entry.code) + L"   " + entry.name;
            if (entry.placement == indicator_catalog::Placement::MainOverlay) row += L"   [主图]";
            text_pool.push_back(row);
            commands.push_back(MakeText(panel_x + 8.f, row_y, text_pool.back().c_str(),
                                        AppState::kText, drawcmd::Z_CURSOR));
        }

        if (row_count == 0) {
            text_pool.emplace_back(L"（无匹配指标）");
            commands.push_back(MakeText(panel_x + 8.f, panel_y + row_h + 2.f,
                                        text_pool.back().c_str(), AppState::kText, drawcmd::Z_CURSOR));
        }
    }

    // ---- 参数面板（指标参数实时调节）----
    {
        const ParamPanelLayout L = ComputeParamPanel(state);
        if (L.visible) {
            const int catalog = state.param_panel_catalog;
            commands.push_back(MakeFillRect(L.x0, L.y0, L.x1, L.y1, AppState::kPanel, drawcmd::Z_CURSOR));
            commands.push_back(MakeStrokeRect(L.x0, L.y0, L.x1, L.y1, AppState::kCross, 1.f,
                                              drawcmd::Z_CURSOR));

            // 标题（含当前参数）
            const std::wstring title =
                L"参数: " + indicator_catalog::ParamTitle(catalog, state.indicator_params[(size_t)catalog]);
            text_pool.push_back(title);
            commands.push_back(MakeText(L.x0 + 4.f, L.y0 + 2.f, text_pool.back().c_str(),
                                        AppState::kGold, drawcmd::Z_CURSOR));

            // 关闭 / 移除按钮
            commands.push_back(MakeFillRect(L.close_x0, L.close_y0, L.close_x1, L.close_y1,
                                            AppState::kPanelSel, drawcmd::Z_CURSOR));
            text_pool.emplace_back(L"×");
            commands.push_back(MakeText(L.close_x0 + 4.f, L.close_y0 + 1.f,
                                        text_pool.back().c_str(), AppState::kText, drawcmd::Z_CURSOR));

            const auto& params = state.indicator_params[(size_t)catalog];
            if (params.empty()) {
                text_pool.emplace_back(L"（该指标无参数）");
                commands.push_back(MakeText(L.x0 + 4.f, L.y0 + 26.f,
                                            text_pool.back().c_str(), AppState::kText, drawcmd::Z_CURSOR));
            } else {
                // 每行：参数名 + 可直接填写的输入框
                for (size_t i = 0; i < L.rows.size(); ++i) {
                    const ParamRowRects& r = L.rows[i];
                    const auto spec    = indicator_catalog::ParamSpecAt(catalog, (int)i);
                    const bool editing = (state.param_edit_row == (int)i &&
                                          state.param_edit_catalog == catalog);

                    text_pool.push_back(std::wstring(spec.name) + L":");
                    commands.push_back(MakeText(L.x0 + 4.f, r.input_y0 + 2.f,
                                                text_pool.back().c_str(), AppState::kText, drawcmd::Z_CURSOR));

                    // 输入框（点击后可直接键入数值）
                    commands.push_back(MakeFillRect(r.input_x0, r.input_y0, r.input_x1, r.input_y1,
                                                    editing ? AppState::kPanelSel : AppState::kBg,
                                                    drawcmd::Z_CURSOR));
                    commands.push_back(MakeStrokeRect(r.input_x0, r.input_y0, r.input_x1, r.input_y1,
                                                      editing ? AppState::kGold : AppState::kText, 1.f,
                                                      drawcmd::Z_CURSOR));

                    std::wstring shown;
                    if (editing) {
                        shown = state.param_edit_text + L"|";        // 编辑中：键入内容 + 光标
                    } else {
                        const float v = (i < params.size()) ? params[i] : spec.def;
                        wchar_t vb[32];
                        if (std::fabs(v - std::round(v)) < 1e-4f) swprintf_s(vb, L"%d", (int)std::round(v));
                        else                                       swprintf_s(vb, L"%.2f", v);
                        shown = vb;
                    }
                    text_pool.push_back(shown);
                    commands.push_back(MakeText(r.input_x0 + 4.f, r.input_y0 + 2.f,
                                                text_pool.back().c_str(), AppState::kText, drawcmd::Z_CURSOR));
                }

                // +/- 快速微调按钮
                for (const ParamButton& b : L.buttons) {
                    commands.push_back(MakeFillRect(b.x0, b.y0, b.x1, b.y1,
                                                    AppState::kPanelSel, drawcmd::Z_CURSOR));
                    text_pool.emplace_back(b.plus ? L"+" : L"-");
                    commands.push_back(MakeText(b.x0 + 5.f, b.y0 + 1.f, text_pool.back().c_str(),
                                                AppState::kText, drawcmd::Z_CURSOR));
                }

                // 删除该条均线（仅条数可变的指标）
                for (const ParamRowRects& r : L.rows) {
                    if (!r.has_del) continue;
                    commands.push_back(MakeFillRect(r.del_x0, r.del_y0, r.del_x1, r.del_y1,
                                                    AppState::kPanelSel, drawcmd::Z_CURSOR));
                    text_pool.emplace_back(L"x");
                    commands.push_back(MakeText(r.del_x0 + 4.f, r.del_y0 + 1.f,
                                                text_pool.back().c_str(), AppState::kText, drawcmd::Z_CURSOR));
                }

                // 添加一条均线
                if (L.has_add) {
                    commands.push_back(MakeFillRect(L.add_x0, L.add_y0, L.add_x1, L.add_y1,
                                                    AppState::kPanelSel, drawcmd::Z_CURSOR));
                    text_pool.emplace_back(L"+ 添加均线");
                    commands.push_back(MakeText(L.add_x0 + 6.f, L.add_y0 + 2.f, text_pool.back().c_str(),
                                                AppState::kGold, drawcmd::Z_CURSOR));
                }
            }
        }
    }
}

// ============================================================
// 渲染入口
// ============================================================
void DrawChart(AppState& state) {
    auto md = state.LockMarketData();
    if (!md) return;
    state.view().SetData(&md->bars);     // 每帧绑定快照中的 bars（后台换数据后自动跟随）

    std::vector<drawcmd::DrawCommand> commands;
    commands.reserve(220);
    std::deque<std::wstring> text_pool;      // 指令里的 text 指针指向这里（deque 引用稳定）

    // 指令里的 mask / color_index / 常量参数指向这两块存储，生命周期覆盖 Execute
    std::vector<std::vector<uint8_t>> mask_scratch;
    std::vector<std::vector<float>>   float_scratch;

    BuildFrame(state, *md, commands, text_pool, &mask_scratch, &float_scratch);
    drawcmd::Execute(state.renderer(), commands,
                     state.pane_maps.empty() ? nullptr : state.pane_maps.data(),
                     (int)state.pane_maps.size(),
                     state.view().FirstVisibleIndex(), state.view().LastVisibleIndex());
}

// ============================================================
// 离屏渲染导出（切换渲染器到离屏目标，渲染后恢复）
// ============================================================
int DumpFrame(AppState& state, const std::wstring& png_path) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    Renderer offscreen;
    Renderer* saved = &state.renderer();
    state.SetRenderer(&offscreen);

    if (!offscreen.InitOffscreen((UINT)state.client_w, (UINT)state.client_h)) {
        state.SetRenderer(saved);
        CoUninitialize();
        return 2;
    }

    offscreen.Begin();
    DrawChart(state);
    offscreen.End();

    const bool png_ok = offscreen.SaveToPng(png_path.c_str());
    std::wstring raw_path = png_path + L".raw";
    const bool raw_ok = offscreen.SaveRawBgra(raw_path.c_str());

    offscreen.Shutdown();
    state.SetRenderer(saved);
    CoUninitialize();
    return (png_ok && raw_ok) ? 0 : 3;
}

} // namespace painter
