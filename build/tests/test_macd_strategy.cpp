// test_macd_strategy.cpp —— 真实数据 MACD 金叉买/死叉卖，三种复权基准对比。
// 指标一律后复权 MACD(12,26,9)；成交/估值分别用 不复权(+因子)/前复权/后复权。
// 本金 10 万、整数手(A股)、A股费率、次根开盘成交。
#include "backtest.h"
#include "KLineData.h"
#include "TdxDayLoader.h"
#include "AdjustFactorStore.h"

#include <cstdio>
#include <string>
#include <vector>

static void report(const char* name, const backtest::BacktestResult& r, double cap) {
    const auto& p = r.perf;
    std::printf("%-10s 期末净值=%.4f 终值=%.0f元 手续费=%.0f元(%.1f%%) 夏普=%.3f 回撤=%.3f 胜率=%.3f 回合=%d\n",
                name, p.terminal_nav, p.terminal_value, p.total_fee, p.total_fee / cap * 100.0,
                p.sharpe, p.max_drawdown, p.win_rate, p.n_trades);
}

int main(int argc, char** argv) {
    std::string root = "C:\\new_tdx64\\vipdoc";
    std::string code = "sh600000";
    std::string adjjson = "database\\adjust_factors.json";
    if (argc > 1) code = argv[1];
    if (argc > 2) root = argv[2];
    if (argc > 3) adjjson = argv[3];

    KLineSeries raw;
    if (!tdx_day::LoadByCode(root, code, raw) || raw.empty()) { std::printf("[FAIL] 加载 %s\n", code.c_str()); return 2; }
    adjust_factor_store::Init(adjjson);
    KLineSeries back = raw;
    adjust_factor_store::ApplyAdjustment(back, 2, code);        // 后复权（算指标）
    const double back_last = back.empty() ? 1.0 : 1.0;          // 因子基准，见下

    // 后复权累计因子序列 = 后复权收盘 / 不复权收盘
    std::vector<double> factor(raw.size(), 1.0);
    for (size_t i = 0; i < raw.size(); ++i)
        if (raw[i].close > 0) factor[i] = back[i].close / raw[i].close;

    // 前复权 = 后复权 / 末后复权因子（现价=真实价）
    double f_last = factor.empty() ? 1.0 : factor.back();
    KLineSeries fore = raw;
    for (size_t i = 0; i < raw.size(); ++i) {
        double k = factor[i] / f_last;
        fore[i].open *= k; fore[i].high *= k; fore[i].low *= k; fore[i].close *= k;
    }

    // 指标：后复权 MACD
    auto m = indicator::CalcMACD(back, 12, 26, 9);
    std::vector<backtest::Signal> sig;
    int golden = 0, death = 0;
    for (size_t i = 1; i < back.size(); ++i) {
        if (indicator::cross(m.dif, m.dea, i)) { sig.push_back(backtest::Buy(raw[i].time));  ++golden; }
        if (indicator::cross(m.dea, m.dif, i)) { sig.push_back(backtest::Sell(raw[i].time)); ++death; }
    }
    std::printf("code=%s bars=%zu 区间%lld~%lld 金叉=%d 死叉=%d\n\n",
                code.c_str(), raw.size(), (long long)raw.front().time, (long long)raw.back().time, golden, death);

    backtest::BacktestConfig cfg;                 // 默认：10万、整数手、A股费率、次开
    // 不复权(真实价)+因子调仓
    report("不复权+因子", backtest::Run(raw,  sig, cfg, factor), cfg.initial_capital);
    // 前复权(现价=真实价，连续，无因子)
    report("前复权",      backtest::Run(fore, sig, cfg, {}),     cfg.initial_capital);
    // 后复权(连续)：整数手会失真，故用 lot_size=1 连续股数
    backtest::BacktestConfig cfg_frac = cfg; cfg_frac.lot_size = 1;
    report("后复权(连续)", backtest::Run(back, sig, cfg_frac, {}), cfg.initial_capital);
    // 后复权(整数手)对照，展示失真
    report("后复权(整数手)", backtest::Run(back, sig, cfg, {}),   cfg.initial_capital);
    return 0;
}
