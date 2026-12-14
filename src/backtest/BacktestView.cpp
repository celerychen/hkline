#include "BacktestView.h"
#include <limits>
#include <algorithm>

namespace backtest_view {

void ResolveRange(const KLineSeries& bars, long long start, long long end,
                  int& first, int& last) {
    first = -1;
    last  = -1;
    if (bars.empty()) return;
    const int n = (int)bars.size();
    first = (start <= 0) ? 0 : -1;
    for (int i = 0; i < n; ++i) {
        if (first < 0 && bars[(size_t)i].time >= start) first = i;
        if (end <= 0) { last = n - 1; continue; }
        if (bars[(size_t)i].time <= end) last = i;
    }
    if (first < 0) first = n;   // start 超过末根 → 无区间
}

ViewData Build(const KLineSeries& bars, const std::string& symbol,
               const std::string& name, int adjust_mode,
               bool is_index, const Config& cfg) {
    ViewData out;
    // 不复权 / 指数 / 空数据 / 参数非法 → 不产出（与既有回测入口口径一致）
    if (adjust_mode == 0 || is_index || symbol.empty() || bars.empty()) return out;
    if (cfg.gain_pct <= 0.0 || cfg.volume_ratio <= 0.0 || cfg.take_profit_pct <= 0.0)
        return out;

    int first = -1, last = -1;
    ResolveRange(bars, cfg.start, cfg.end, first, last);
    if (first < 0 || last < first || first >= (int)bars.size()) return out;

    const KLineSeries slice(bars.begin() + first, bars.begin() + last + 1);

    backtest::BacktestConfig bc;
    bc.symbol = symbol;
    bc.name   = name;
    auto rr = backtest::RunWithRules(
        slice, {}, bc,
        backtest::VolumeBreakoutBuyRule{cfg.gain_pct / 100.0, cfg.volume_ratio, 12.0},
        backtest::TwoDayTakeProfitExitRule{cfg.take_profit_pct / 100.0, 0.001});
    if (!rr.ok) return out;

    out.enabled     = true;
    out.symbol      = symbol;
    out.adjust_mode = adjust_mode;
    out.bar_count   = bars.size();
    out.first       = first;
    last = std::min(last, (int)bars.size() - 1);
    out.last        = last;
    out.first_time  = bars[(size_t)first].time;
    out.last_time   = bars[(size_t)last].time;
    out.perf        = rr.perf;

    // 全量对齐：区间外 NaN → 绘制层按断点留空
    const float nan = std::numeric_limits<float>::quiet_NaN();
    out.nav.assign(bars.size(), nan);
    out.drawdown.assign(bars.size(), nan);
    const size_t m = std::min(rr.bars.size(), slice.size());
    for (size_t i = 0; i < m; ++i) {
        out.nav[(size_t)first + i]      = (float)rr.bars[i].nav;
        // 绘制口径：回撤向下画成负值（-5%），与绩效指标 perf.max_drawdown 的正数口径分开
        out.drawdown[(size_t)first + i] = -(float)rr.bars[i].drawdown;
    }

    out.trades.reserve(rr.trades.size());
    for (auto tr : rr.trades) {
        if (tr.entry_index >= 0) tr.entry_index += first;
        if (tr.exit_index  >= 0) tr.exit_index  += first;
        out.trades.push_back(tr);
    }
    return out;
}

ViewData FromResult(const KLineSeries& bars, const std::string& symbol,
                    int adjust_mode, int first, int last,
                    const backtest::BacktestResult& rr) {
    ViewData out;
    if (!rr.ok || bars.empty() || first < 0 || last < first ||
        last >= (int)bars.size()) return out;
    out.enabled = true;
    out.symbol = symbol;
    out.adjust_mode = adjust_mode;
    out.bar_count = bars.size();
    out.first = first;
    out.last = last;
    out.first_time = bars[(size_t)first].time;
    out.last_time = bars[(size_t)last].time;
    out.perf = rr.perf;
    out.nav.assign(bars.size(), std::numeric_limits<float>::quiet_NaN());
    out.drawdown.assign(bars.size(), std::numeric_limits<float>::quiet_NaN());
    const int n = std::min((int)rr.bars.size(), last - first + 1);
    for (int i = 0; i < n; ++i) {
        out.nav[(size_t)(first + i)] = (float)rr.bars[(size_t)i].nav;
        // 绘制口径：回撤向下画成负值（-5%），与绩效指标 perf.max_drawdown 的正数口径分开
        out.drawdown[(size_t)(first + i)] = -(float)rr.bars[(size_t)i].drawdown;
    }
    out.trades = rr.trades;
    for (auto& tr : out.trades) {
        tr.entry_index += first;
        tr.exit_index += first;
    }
    return out;
}

} // namespace backtest_view
