// backtest.cpp —— 信号解析 + 旧入口适配（撮合逻辑在 backtest.h 的模板引擎里）
#include "backtest.h"

#include <algorithm>
#include <cmath>

namespace backtest {

namespace {

// 目标动作 → 目标权重（考虑 allow_short / max_leverage）
double TargetWeight(const Signal& s, const BacktestConfig& cfg) {
    double w = 1.0;
    switch (s.action) {
        case Action::Buy:   w =  1.0; break;
        case Action::Sell:  w =  0.0; break;
        case Action::Short: w = -1.0; break;
        case Action::Weight:w =  s.weight; break;
    }
    if (!cfg.allow_short && w < 0.0) w = 0.0;
    if (w >  cfg.max_leverage) w =  cfg.max_leverage;
    if (w < -cfg.max_leverage) w = -cfg.max_leverage;
    return w;
}

// 夹取权重序列（RunWeights 口径）
double ClampWeight(double w, const BacktestConfig& cfg) {
    if (!cfg.allow_short && w < 0.0) w = 0.0;
    if (w >  cfg.max_leverage) w =  cfg.max_leverage;
    if (w < -cfg.max_leverage) w = -cfg.max_leverage;
    return w;
}

// 最后一根 time <= t 的 bar 索引；全部 > t 返回 -1。bars 升序。
int LastIndexAtOrBefore(const KLineSeries& bars, int64_t t) {
    auto it = std::upper_bound(bars.begin(), bars.end(), t,
                               [](int64_t value, const Bar& b) { return value < b.time; });
    if (it == bars.begin()) return -1;
    return static_cast<int>((it - bars.begin()) - 1);
}

}  // namespace

std::vector<std::pair<int, double>> ResolveSignals(const KLineSeries& bars,
                                                   const std::vector<Signal>& signals,
                                                   const BacktestConfig& cfg) {
    std::vector<std::pair<int, double>> out;
    if (bars.empty()) return out;
    const int n = static_cast<int>(bars.size());

    std::vector<size_t> order(signals.size());
    for (size_t i = 0; i < signals.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(),
                     [&](size_t a, size_t b) { return signals[a].signal_time < signals[b].signal_time; });

    std::vector<std::pair<int, double>> raw;
    for (size_t oi : order) {
        const Signal& s = signals[oi];
        const int confirm = LastIndexAtOrBefore(bars, s.signal_time);
        if (confirm < 0) continue;
        const int exec = (cfg.exec == ExecMode::NextBarOpen) ? confirm + 1 : confirm;
        if (exec > n - 1) continue;
        raw.emplace_back(exec, TargetWeight(s, cfg));
    }
    for (size_t i = 0; i < raw.size(); ++i) {
        if (i + 1 < raw.size() && raw[i + 1].first == raw[i].first) continue;
        out.push_back(raw[i]);
    }
    return out;
}

std::vector<double> ResolveSignalTargets(const KLineSeries& bars,
                                         const std::vector<Signal>& signals,
                                         const BacktestConfig& cfg) {
    std::vector<double> out(bars.size(), std::numeric_limits<double>::quiet_NaN());
    if (bars.empty()) return out;

    std::vector<size_t> order(signals.size());
    for (size_t i = 0; i < signals.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(),
                     [&](size_t a, size_t b) { return signals[a].signal_time < signals[b].signal_time; });

    // 同一根 bar 上多个信号：后者为准
    for (size_t oi : order) {
        const Signal& s = signals[oi];
        const int confirm = LastIndexAtOrBefore(bars, s.signal_time);
        if (confirm < 0) continue;
        out[confirm] = TargetWeight(s, cfg);
    }
    return out;
}

std::vector<double> WeightsToTargets(const KLineSeries& bars,
                                     const std::vector<double>& weights,
                                     const BacktestConfig& cfg) {
    std::vector<double> out(bars.size(), std::numeric_limits<double>::quiet_NaN());
    const int n = static_cast<int>(bars.size());
    const int m = std::min(n, static_cast<int>(weights.size()));
    double prev = 0.0;                       // 初始空仓
    for (int i = 0; i < m; ++i) {
        const double w = ClampWeight(weights[i], cfg);
        if (std::fabs(w - prev) < 1e-12) continue;   // 目标未变 → 不再平衡、不换手
        out[i] = w;
        prev = w;
    }
    return out;
}

BacktestResult Run(const KLineSeries& bars,
                   const std::vector<Signal>& signals,
                   const BacktestConfig& cfg,
                   const std::vector<double>& adj_factor) {
    if (cfg.exec == ExecMode::CurrentBarClose)
        return RunWithRules(bars, signals, cfg,
                            LegacyWeightRule<ExecMode::CurrentBarClose>{}, NoRule{}, adj_factor);
    return RunWithRules(bars, signals, cfg,
                        LegacyWeightRule<ExecMode::NextBarOpen>{}, NoRule{}, adj_factor);
}

BacktestResult RunWeights(const KLineSeries& bars,
                          const std::vector<double>& weights,
                          const BacktestConfig& cfg,
                          const std::vector<double>& adj_factor) {
    if (cfg.exec == ExecMode::CurrentBarClose)
        return RunWeightsWithRules(bars, weights, cfg,
                                   LegacyWeightRule<ExecMode::CurrentBarClose>{}, NoRule{}, adj_factor);
    return RunWeightsWithRules(bars, weights, cfg,
                               LegacyWeightRule<ExecMode::NextBarOpen>{}, NoRule{}, adj_factor);
}

}  // namespace backtest
