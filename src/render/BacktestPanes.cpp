#include "BacktestPanes.h"
#include "DrawCommand.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <deque>
#include <limits>

namespace backtest_panes {

namespace {

constexpr float kGridDash = 4.f;
bool IsValid(float v) { return v == v; }   // NaN = 区间外留空

drawcmd::DrawCommand MakeText(float x, float y, const wchar_t* text, plat::Color color) {
    drawcmd::DrawCommand c;
    c.prim = drawcmd::Prim::Text;
    c.z = drawcmd::Z_OVERLAY;
    c.text = text;
    c.text_x = x;
    c.text_y = y;
    c.style.color = color;
    return c;
}

drawcmd::DrawCommand MakeLineSeg(float x1, float y1, float x2, float y2,
                                 plat::Color color, int z, float dash = 0.f) {
    drawcmd::DrawCommand c;
    c.prim = drawcmd::Prim::LineSeg;
    c.z = z;
    c.rect[0] = x1; c.rect[1] = y1; c.rect[2] = x2; c.rect[3] = y2;
    c.style.color = color;
    c.style.stroke = 1.f;
    c.style.dash = dash;
    return c;
}

drawcmd::DrawCommand MakeSeries(int pane, const std::vector<float>& values,
                                plat::Color color) {
    drawcmd::DrawCommand c;
    c.prim = drawcmd::Prim::Line;
    c.pane = pane;
    c.z = drawcmd::Z_SERIES;
    c.values.y1 = values.empty() ? nullptr : values.data();
    c.values.count = (int)values.size();
    c.style.color = color;
    c.style.stroke = 1.4f;
    return c;
}

drawcmd::DrawCommand MakeClip(float l, float t, float r, float b) {
    drawcmd::DrawCommand c;
    c.prim = drawcmd::Prim::ClipPush;
    c.rect[0] = l; c.rect[1] = t; c.rect[2] = r; c.rect[3] = b;
    return c;
}
drawcmd::DrawCommand MakeClipPop() {
    drawcmd::DrawCommand c;
    c.prim = drawcmd::Prim::ClipPop;
    return c;
}

// 量程：净值含 1.0 基线、留 2% 边距；回撤 0~max 同样留边距。
void RangeOf(const std::vector<float>& v, float seed_lo, float seed_hi,
             int first, int last, float& vmin, float& vmax) {
    float lo = seed_lo, hi = seed_hi;
    for (int i = std::max(0, first); i <= last && i < (int)v.size(); ++i) {
        const float x = v[(size_t)i];
        if (!IsValid(x)) continue;
        lo = std::min(lo, x);
        hi = std::max(hi, x);
    }
    const float span = std::max(1e-6f, hi - lo);
    vmin = lo - span * 0.02f;
    vmax = hi + span * 0.02f;
}

void DrawGrid(const drawcmd::PaneMapping& mapping,
              std::vector<drawcmd::DrawCommand>& commands,
              std::deque<std::wstring>& text_pool, float plot_right, bool pct) {
    const float sub_h = mapping.bottom - mapping.top;
    const int lines = std::clamp((int)std::lround(sub_h / 40.f), 2, 5);
    for (int i = 1; i <= lines; ++i) {
        const float y = mapping.top + sub_h * (float)i / (float)(lines + 1);
        commands.push_back(MakeLineSeg(0, y, plot_right, y, AppState::kGrid,
                                       drawcmd::Z_GRID, kGridDash));
        const float val = mapping.YToValue(y);
        wchar_t buf[32];
        if (pct) std::swprintf(buf, 32, L"%.2f%%", val * 100.f);
        else     std::swprintf(buf, 32, L"%.3f", val);
        text_pool.emplace_back(buf);
        commands.push_back(MakeText(plot_right + 4.f, y - 7.f,
                                    text_pool.back().c_str(), AppState::kText));
    }
}

void DrawOnePane(const drawcmd::PaneMapping& mapping, const PaneRect& rect,
                 int pane, const wchar_t* title,
                 const std::vector<float>& values, plat::Color color,
                 float plot_right, bool pct, int probe,
                 std::vector<drawcmd::DrawCommand>& commands,
                 std::deque<std::wstring>& text_pool) {
    // 标题 + 光标处当前值（对齐指标子图图例：跟随十字光标，无光标取区间末根）
    float legend_x = 4.f;
    text_pool.emplace_back(title);
    commands.push_back(MakeText(legend_x, mapping.top + 1.f, text_pool.back().c_str(), color));
    legend_x += 16.f * (float)wcslen(title) + 8.f;

    wchar_t buf[32];
    if (probe >= 0 && probe < (int)values.size() && IsValid(values[(size_t)probe])) {
        const float v = values[(size_t)probe];
        if (pct) std::swprintf(buf, 32, L"%+.2f%%", v * 100.f);
        else     std::swprintf(buf, 32, L"%.4f", v);
    } else {
        std::swprintf(buf, 32, L"--");
    }
    text_pool.emplace_back(buf);
    commands.push_back(MakeText(legend_x, mapping.top + 1.f, text_pool.back().c_str(), color));

    DrawGrid(mapping, commands, text_pool, plot_right, pct);

    commands.push_back(MakeClip(0, rect.top, plot_right, rect.bottom));
    commands.push_back(MakeSeries(pane, values, color));
    commands.push_back(MakeClipPop());
}

} // namespace

int ExtraPaneCount(const AppState& state) {
    return state.backtest_view.enabled ? 2 : 0;
}

void AssignSlots(AppState& state) {
    if (!state.backtest_view.enabled) {
        state.backtest_nav_slot = -1;
        state.backtest_dd_slot  = -1;
        return;
    }
    const int n = (int)state.sub_rects.size();
    state.backtest_nav_slot = n >= 2 ? n - 2 : -1;
    state.backtest_dd_slot  = n >= 1 ? n - 1 : -1;
}

void FillMappings(AppState& state, int first, int last) {
    const auto& v = state.backtest_view;
    if (!v.enabled) return;
    if (state.backtest_nav_slot >= 0) {
        float lo, hi;
        RangeOf(v.nav, 1.f, 1.f, first, last, lo, hi);
        drawcmd::PaneMapping& m = state.pane_maps[(size_t)state.backtest_nav_slot + 1];
        m.vmin = lo; m.vmax = hi;
    }
    if (state.backtest_dd_slot >= 0) {
        // drawdown 已是负值（0 在顶、向下为负）：量程 = [最负, 0]，0 作上基线
        float lo, hi;
        RangeOf(v.drawdown, 0.f, 0.f, first, last, lo, hi);
        drawcmd::PaneMapping& m = state.pane_maps[(size_t)state.backtest_dd_slot + 1];
        m.vmin = lo; m.vmax = 0.f;
    }
}

void Draw(AppState& state, const KLineSeries& bars,
          std::vector<drawcmd::DrawCommand>& commands,
          std::deque<std::wstring>& text_pool,
          float plot_right, float bar_width) {
    (void)bars;
    (void)bar_width;
    const auto& v = state.backtest_view;
    if (!v.enabled) return;
    const int nav_slot = state.backtest_nav_slot;
    const int dd_slot  = state.backtest_dd_slot;
    if (nav_slot < 0 || dd_slot < 0) return;

    // 图例取值：跟随十字光标；无光标时取区间末根（与指标子图口径一致）
    int probe = v.last;
    if (state.view().HasCrosshair()) {
        const int ci = state.view().CrossIndex();
        if (ci >= v.first && ci <= v.last) probe = ci;
    }

    DrawOnePane(state.pane_maps[(size_t)nav_slot + 1], state.sub_rects[(size_t)nav_slot],
                nav_slot + 1, L"净值 NAV", v.nav, AppState::kGold,
                plot_right, false, probe, commands, text_pool);
    DrawOnePane(state.pane_maps[(size_t)dd_slot + 1], state.sub_rects[(size_t)dd_slot],
                dd_slot + 1, L"回撤 Drawdown", v.drawdown, AppState::kDown,
                plot_right, true, probe, commands, text_pool);
}

} // namespace backtest_panes
