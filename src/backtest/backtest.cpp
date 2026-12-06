// backtest.cpp —— 信号解析 + 逐 bar 净值引擎 + 回合交易配对 + A股手续费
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

// 最后一根 time <= t 的 bar 索引；全部 > t 返回 -1。bars 升序。
int LastIndexAtOrBefore(const KLineSeries& bars, int64_t t) {
    auto it = std::upper_bound(bars.begin(), bars.end(), t,
                               [](int64_t value, const Bar& b) { return value < b.time; });
    if (it == bars.begin()) return -1;
    return static_cast<int>((it - bars.begin()) - 1);
}

inline bool IsPos(double w) { return w > 1e-12; }
inline bool IsNeg(double w) { return w < -1e-12; }
inline bool Flat (double w) { return std::fabs(w) <= 1e-12; }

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

    // 逐信号求成交索引；同 exec_index 仅保留最后一个（列表后者为准）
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
    return out;   // 按 exec_index 升序
}

static BacktestResult RunImpl(const KLineSeries& bars,
                              const std::vector<std::pair<int, double>>& execs,
                              const BacktestConfig& cfg,
                              const std::vector<double>& adj_factor) {
    BacktestResult res;
    const int n = static_cast<int>(bars.size());
    if (n == 0) { res.error = "empty bars"; return res; }
    const bool use_factor = (adj_factor.size() == bars.size());
    const int  lot = cfg.lot_size > 0 ? cfg.lot_size : 1;

    size_t ei = 0;

    // 绝对记账（元）：equity = cash + shares × price。shares 为股数（整数手，除权后按因子调整）。
    double cash = cfg.initial_capital, shares = 0.0;
    double total_fee = 0.0;
    double prev_nav = 1.0, peak_nav = 1.0;

    // 进行中的回合
    bool    rt_open = false;
    int     entry_index = -1;
    int64_t entry_time = 0;
    double  entry_price = 0.0, entry_shares = 0.0, entry_cost = 0.0, entry_fee_paid = 0.0;
    bool    rt_short = false;

    res.bars.reserve(n);

    for (int t = 0; t < n; ++t) {
        const Bar& b = bars[t];

        // (a) 除权除息调整：按后复权因子比值调整持股数，消除原始价跳空（送转/分红再投资口径）
        if (use_factor && t > 0 && adj_factor[t - 1] > 0.0) {
            const double ratio = adj_factor[t] / adj_factor[t - 1];
            if (ratio != 1.0) shares *= ratio;
        }

        const double exec_px = (cfg.exec == ExecMode::CurrentBarClose) ? b.close : b.open;
        bool executed_this_bar = false;

        // (b) 开盘撮合
        if (ei < execs.size() && execs[ei].first == t && exec_px > 0.0 && std::isfinite(exec_px)) {
            const double target = execs[ei].second;                 // 目标权重
            const double equity_open = cash + shares * exec_px;

            // 目标股数：按真实价取整数手
            double target_shares;
            if (target >= 0.0) target_shares =  std::floor(( target * equity_open) / (exec_px * lot)) * lot;
            else               target_shares = -std::floor((-target * equity_open) / (exec_px * lot)) * lot;
            // 净买入受可用现金约束（含买入费）；只在需要买更多股时封顶，绝不放大目标
            const double delta0 = target_shares - shares;
            if (delta0 > 0) {
                const double max_add = std::floor(cash / (exec_px * (1.0 + cfg.fees.BuyRate()) * lot)) * lot;
                if (delta0 > max_add) target_shares = shares + std::max(0.0, max_add);
            }

            const double delta = target_shares - shares;
            if (std::fabs(delta) * exec_px > 1.0) {                 // 至少 1 股才下单
                executed_this_bar = true;
                const double notional = std::fabs(delta) * exec_px;
                const bool   sell_side = delta < 0.0;
                double fee = notional * (sell_side ? cfg.fees.SellRate() : cfg.fees.BuyRate());
                if (fee < cfg.fees.min_commission) fee = cfg.fees.min_commission;
                total_fee += fee;

                const bool was_pos = std::fabs(shares) > 1e-9;
                const bool now_pos = std::fabs(target_shares) > 1e-9;
                const bool flip    = was_pos && now_pos && ((shares > 0) != (target_shares > 0));

                const double close_mag = was_pos ? std::fabs(shares) : 0.0;
                const double open_mag  = now_pos ? std::fabs(target_shares) : 0.0;
                const double mag_sum   = close_mag + open_mag;
                double fee_close = (mag_sum > 0) ? fee * (close_mag / mag_sum) : fee;
                double fee_open  = (mag_sum > 0) ? fee * (open_mag  / mag_sum) : 0.0;

                // 平旧回合：回到空仓或反手
                if (rt_open && (!now_pos || flip)) {
                    Trade tr;
                    tr.entry_index = entry_index; tr.entry_time = entry_time;
                    tr.entry_price = entry_price; tr.entry_shares = entry_shares;
                    tr.exit_index  = t;           tr.exit_time  = b.time;
                    tr.exit_price  = exec_px;     tr.is_short   = rt_short;
                    const double exit_shares = std::fabs(shares);   // 平仓前持仓（已含因子调整）
                    if (!rt_short) {
                        const double proceeds = exit_shares * exec_px - fee_close;
                        tr.pnl       = proceeds - entry_cost;
                        tr.gross_ret = entry_shares * entry_price > 0
                            ? (exit_shares * exec_px - entry_shares * entry_price) / (entry_shares * entry_price) : 0.0;
                    } else {
                        const double buyback = exit_shares * exec_px + fee_close;
                        tr.pnl       = entry_cost - buyback;
                        tr.gross_ret = entry_shares * entry_price > 0
                            ? (entry_shares * entry_price - exit_shares * exec_px) / (entry_shares * entry_price) : 0.0;
                    }
                    tr.fee     = entry_fee_paid + fee_close;
                    tr.net_ret = entry_cost > 0 ? tr.pnl / entry_cost : 0.0;
                    tr.bars_held = t - entry_index;
                    tr.is_win    = tr.pnl > 0.0;
                    res.trades.push_back(tr);
                    rt_open = false;
                }

                // 开新回合
                if (now_pos && !rt_open) {
                    rt_open     = true;
                    entry_index = t; entry_time = b.time;
                    entry_price = exec_px; entry_shares = std::fabs(target_shares);
                    rt_short    = (target_shares < 0);
                    entry_fee_paid = fee_open;
                    entry_cost  = rt_short ? (entry_shares * exec_px - fee_open)   // 卖出净得
                                           : (entry_shares * exec_px + fee_open);  // 买入投入(含费)
                }

                // 记账
                cash   -= delta * exec_px + fee;
                shares  = target_shares;
            }
            ++ei;
        }

        // (c) 收盘估值
        const double equity = cash + shares * b.close;
        const double nav = cfg.initial_capital > 0 ? equity / cfg.initial_capital : 1.0;
        if (nav > peak_nav) peak_nav = nav;
        const double dd = peak_nav > 0 ? (peak_nav - nav) / peak_nav : 0.0;

        BarResult br;
        br.time = b.time; br.open = b.open; br.close = b.close;
        br.shares = shares; br.cash = cash; br.equity = equity;
        br.position = equity > 0 ? shares * b.close / equity : 0.0;
        br.nav = nav;
        br.ret = (t == 0) ? 0.0 : (prev_nav > 0 ? nav / prev_nav - 1.0 : 0.0);
        br.drawdown = dd;
        br.executed = executed_this_bar ? 1 : 0;
        res.bars.push_back(br);
        prev_nav = nav;
    }

    // 末根仍未平仓：按最后收盘强平（不再另收费）
    if (rt_open && n > 0) {
        Trade tr;
        tr.entry_index = entry_index; tr.entry_time = entry_time;
        tr.entry_price = entry_price; tr.entry_shares = entry_shares;
        tr.exit_index  = n - 1;       tr.exit_time  = bars[n - 1].time;
        tr.exit_price  = bars[n - 1].close;   tr.is_short = rt_short;
        const double exit_shares = std::fabs(shares);
        if (!rt_short) {
            tr.pnl = exit_shares * tr.exit_price - entry_cost;
            tr.gross_ret = entry_shares * entry_price > 0
                ? (exit_shares * tr.exit_price - entry_shares * entry_price) / (entry_shares * entry_price) : 0.0;
        } else {
            tr.pnl = entry_cost - exit_shares * tr.exit_price;
            tr.gross_ret = entry_shares * entry_price > 0
                ? (entry_shares * entry_price - exit_shares * tr.exit_price) / (entry_shares * entry_price) : 0.0;
        }
        tr.fee = entry_fee_paid;
        tr.net_ret = entry_cost > 0 ? tr.pnl / entry_cost : 0.0;
        tr.bars_held = (n - 1) - entry_index;
        tr.is_win = tr.pnl > 0.0;
        res.trades.push_back(tr);
    }

    res.perf = ComputePerformance(res.bars, res.trades, cfg, total_fee);
    res.ok = true;
    return res;
}

BacktestResult Run(const KLineSeries& bars,
                   const std::vector<Signal>& signals,
                   const BacktestConfig& cfg,
                   const std::vector<double>& adj_factor) {
    return RunImpl(bars, ResolveSignals(bars, signals, cfg), cfg, adj_factor);
}

BacktestResult RunWeights(const KLineSeries& bars,
                          const std::vector<double>& weights,
                          const BacktestConfig& cfg,
                          const std::vector<double>& adj_factor) {
    const int n = static_cast<int>(bars.size());
    std::vector<std::pair<int, double>> execs;
    if (n == 0 || weights.empty()) return RunImpl(bars, execs, cfg, adj_factor);
    const int m = std::min(n, static_cast<int>(weights.size()));
    double prev = 0.0;                       // 初始空仓
    for (int i = 0; i < m; ++i) {
        double w = weights[i];
        if (!cfg.allow_short && w < 0.0) w = 0.0;
        if (w >  cfg.max_leverage) w =  cfg.max_leverage;
        if (w < -cfg.max_leverage) w = -cfg.max_leverage;
        if (std::fabs(w - prev) < 1e-12) continue;   // 目标未变 → 不再平衡、不换手
        const int ex = (cfg.exec == ExecMode::NextBarOpen) ? i + 1 : i;
        if (ex > n - 1) continue;                     // 无下一根可成交
        execs.emplace_back(ex, w);
        prev = w;
    }
    return RunImpl(bars, execs, cfg, adj_factor);
}

}  // namespace backtest
