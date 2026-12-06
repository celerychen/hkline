// test_macd_trend.cpp —— MACD金叉 + MA60斜率过滤 的带权重策略。
// 规则：金叉 且 MA60斜率为正 → 半仓买入(w=0.5)；死叉 → 全部清仓(w=0)。仓位在 0↔0.5 之间。
// 用 RunWeights；指标后复权，成交不复权真实价+因子调仓，10万本金，整数手。
#include "backtest.h"
#include "KLineData.h"
#include "TdxDayLoader.h"
#include "AdjustFactorStore.h"

#include <cstdio>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    std::string root = "C:\\new_tdx64\\vipdoc";
    std::string code = "sh600000";
    std::string adjjson = "database\\adjust_factors.json";
    if (argc > 1) code = argv[1];
    if (argc > 2) root = argv[2];
    if (argc > 3) adjjson = argv[3];

    KLineSeries raw;
    if (!tdx_day::LoadByCode(root, code, raw) || raw.empty()) { std::printf("[FAIL] %s\n", code.c_str()); return 2; }
    adjust_factor_store::Init(adjjson);
    KLineSeries back = raw;
    adjust_factor_store::ApplyAdjustment(back, 2, code);          // 后复权（算指标）

    std::vector<double> factor(raw.size(), 1.0);
    for (size_t i = 0; i < raw.size(); ++i)
        if (raw[i].close > 0) factor[i] = back[i].close / raw[i].close;

    auto macd = indicator::CalcMACD(back, 12, 26, 9);
    auto ma60 = indicator::MA(back, 60);

    // 逐根目标权重：金叉+MA60斜率正→半仓(0.5)；死叉→清仓(0)；否则维持。仓位在 0↔0.5。
    const size_t n = raw.size();
    std::vector<double> w(n, 0.0);
    double pos = 0.0;
    int rebal = 0; double prev = 0.0;
    int half_bars = 0;
    for (size_t i = 1; i < n; ++i) {
        bool golden  = indicator::cross(macd.dif, macd.dea, i);   // DIF 上穿 DEA
        bool death   = indicator::cross(macd.dea, macd.dif, i);   // DEA 上穿 DIF == DIF 下穿 DEA
        bool ma60_up = IsValid(ma60[i]) && IsValid(ma60[i - 1]) && ma60[i] > ma60[i - 1];
        if (golden && ma60_up) pos = 0.5;   // 金叉 + MA60斜率向上 → 半仓买入
        else if (death)        pos = 0.0;   // 死叉 → 全部清仓
        w[i] = pos;
        if (w[i] != prev) { ++rebal; prev = w[i]; }
        if (pos > 0.01) ++half_bars;
    }

    std::printf("code=%s bars=%zu 区间%lld~%lld\n", code.c_str(), n,
                (long long)raw.front().time, (long long)raw.back().time);
    std::printf("权重变化次数(再平衡)=%d  半仓bar数=%d  空仓bar数=%zu\n",
                rebal, half_bars, n - (size_t)half_bars);

    backtest::BacktestConfig cfg;                                  // 10万、整数手、A股费率、次开
    auto r = backtest::RunWeights(raw, w, cfg, factor);
    if (!r.ok) { std::printf("[FAIL] %s\n", r.error.c_str()); return 3; }

    const auto& p = r.perf;
    std::printf("\n===== 绩效（金叉+MA60斜率→半仓买入，死叉→全部清仓）=====\n");
    std::printf("期末净值=%.4f  终值=%.0f元  总收益=%.4f  年化=%.4f\n",
                p.terminal_nav, p.terminal_value, p.total_return, p.annual_return);
    std::printf("夏普=%.4f  年化波动=%.4f  最大回撤=%.4f  Calmar=%.4f\n",
                p.sharpe, p.annual_vol, p.max_drawdown, p.calmar);
    std::printf("胜率=%.4f (胜%d 负%d)  盈亏比=%.4f  期望=%.5f\n",
                p.win_rate, p.n_wins, p.n_losses, p.profit_factor, p.expectancy);
    std::printf("手续费=%.0f元 (占本金%.1f%%)  回合数=%d\n",
                p.total_fee, p.total_fee / cfg.initial_capital * 100.0, p.n_trades);

    // 零费对照（显式把各费率清零）
    backtest::BacktestConfig nc = cfg;
    nc.fees.commission_rate = nc.fees.min_commission = nc.fees.stamp_tax_rate = nc.fees.transfer_rate = 0.0;
    auto rg = backtest::RunWeights(raw, w, nc, factor);
    std::printf("零费期末净值=%.4f (毛收益=%.1f%%)  → 手续费吃掉 %.1f 个百分点\n",
                rg.perf.terminal_nav, (rg.perf.terminal_nav - 1) * 100,
                (rg.perf.terminal_nav - p.terminal_nav) * 100);

    // 分段胜率：策略从不空仓，"回合"退化；改按「每次再平衡→下次」这段持仓的盈亏统计
    std::vector<int> rebs;
    for (size_t i = 0; i < r.bars.size(); ++i) if (r.bars[i].executed) rebs.push_back((int)i);
    int seg = 0, segwin = 0; double seg_ret_sum = 0.0;
    for (size_t k = 0; k + 1 < rebs.size(); ++k) {
        double ret = r.bars[rebs[k + 1]].nav / r.bars[rebs[k]].nav - 1.0;
        ++seg; seg_ret_sum += ret; if (ret > 0) ++segwin;
    }
    if (!rebs.empty()) {  // 最后一段到末根
        double ret = r.bars.back().nav / r.bars[rebs.back()].nav - 1.0;
        ++seg; seg_ret_sum += ret; if (ret > 0) ++segwin;
    }
    std::printf("\n分段胜率（每次调仓到下次这段赚的比例）= %.4f  (%d/%d 段盈利)\n",
                seg ? (double)segwin / seg : 0.0, segwin, seg);
    std::printf("分段平均收益=%.4f  平均每次持仓段收益\n", seg ? seg_ret_sum / seg : 0.0);
    return 0;
}
