// metrics.cpp —— 绩效汇总（公式对齐 src/py/evaluate.py：252 年化、√252 夏普）
#include "backtest.h"

#include <cmath>
#include <limits>

namespace backtest {

namespace {
constexpr double kTradingDays = 252.0;   // 年化基数（对齐 py TRADING_DAYS）
}

Performance ComputePerformance(const std::vector<BarResult>& bars,
                              const std::vector<Trade>& trades,
                              const BacktestConfig& cfg,
                              double total_fee) {
    Performance p;
    const int n = static_cast<int>(bars.size());
    p.n_bars = n;
    if (n == 0) return p;

    p.terminal_nav   = bars.back().nav;
    p.terminal_value = p.terminal_nav * cfg.initial_capital;
    p.total_return   = p.terminal_nav - 1.0;
    p.total_fee      = total_fee;

    // ---- 逐 bar 收益率序列（跳过首根 ret=0）----
    const int m = n - 1;
    double sum = 0.0, sum2 = 0.0;
    for (int t = 1; t < n; ++t) {
        const double r = bars[t].ret;
        sum  += r;
        sum2 += r * r;
    }
    if (m > 0) {
        const double mean = sum / m;
        const double var  = (m > 1) ? (sum2 - sum * sum / m) / (m - 1) : 0.0;  // 样本方差
        const double sd   = std::sqrt(var > 0 ? var : 0.0);
        p.annual_vol = sd * std::sqrt(kTradingDays);
        if (sd > 0) {
            p.sharpe = (mean * kTradingDays - cfg.risk_free) / (sd * std::sqrt(kTradingDays));
        }
    }

    // 年化收益：由期末净值几何外推
    if (m > 0 && p.terminal_nav > 0.0) {
        p.annual_return = std::pow(p.terminal_nav, kTradingDays / m) - 1.0;
    }

    // 最大回撤：逐 bar drawdown 取最大
    double mdd = 0.0;
    for (const auto& b : bars) if (b.drawdown > mdd) mdd = b.drawdown;
    p.max_drawdown = mdd;
    p.calmar = (mdd > 0.0) ? p.annual_return / mdd : 0.0;

    // ---- 回合交易统计 ----
    int wins = 0, losses = 0;
    double gross_win = 0.0, gross_loss = 0.0, sum_net = 0.0;
    for (const auto& tr : trades) {
        sum_net += tr.net_ret;
        if (tr.net_ret > 0.0) { ++wins; gross_win  += tr.net_ret; }
        else if (tr.net_ret < 0.0) { ++losses; gross_loss += -tr.net_ret; }
    }
    p.n_trades = static_cast<int>(trades.size());
    p.n_wins   = wins;
    p.n_losses = losses;
    if (p.n_trades > 0) {
        p.win_rate   = static_cast<double>(wins) / p.n_trades;
        p.expectancy = sum_net / p.n_trades;
    }
    if (gross_loss > 0.0) p.profit_factor = gross_win / gross_loss;
    else if (gross_win > 0.0) p.profit_factor = std::numeric_limits<double>::infinity();
    if (wins > 0)   p.avg_win  = gross_win  / wins;
    if (losses > 0) p.avg_loss = -gross_loss / losses;

    return p;
}

}  // namespace backtest
