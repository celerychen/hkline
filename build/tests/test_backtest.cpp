// test_backtest.cpp —— 通用回测引擎自测（新口径：不复权真实价、10万本金、整数手、绝对元记账）
// 用零费配置隔离校验净值/成交时点/胜负/回撤；再用默认费率单独校验手续费。
#include "backtest.h"

#include <cmath>
#include <cstdio>
#include <vector>

using namespace backtest;

static int g_fail = 0;
static void check(bool c, const char* m) { printf("[%s] %s\n", c ? "PASS" : "FAIL", m); if (!c) ++g_fail; }
static void near(double a, double b, double tol, const char* m) {
    bool ok = std::fabs(a - b) <= tol;
    printf("[%s] %s (got %.6f want %.6f)\n", ok ? "PASS" : "FAIL", m, a, b); if (!ok) ++g_fail;
}
static Bar mk(int64_t tm, double o, double c) {
    Bar b; b.time = tm; b.open = o; b.high = std::max(o, c); b.low = std::min(o, c); b.close = c; return b;
}

int main() {
    BacktestConfig nocost;                       // 零费、整数手、10万
    nocost.fees = FeeConfig{};
    nocost.fees.commission_rate = nocost.fees.min_commission = nocost.fees.stamp_tax_rate = nocost.fees.transfer_rate = 0;

    // Case A：多头回合，next-bar-open，零费
    {
        KLineSeries bars = { mk(1,10,10), mk(2,10,11), mk(3,11,12), mk(4,12,13), mk(5,13,14) };
        auto r = Run(bars, { Buy(1), Sell(3) }, nocost);
        near(r.bars[1].nav, 1.10, 1e-9, "A nav@buy-close=1.10");
        near(r.perf.terminal_nav, 1.20, 1e-9, "A terminal=1.20");
        check(r.trades.size() == 1, "A one round-trip");
        if (!r.trades.empty()) {
            near(r.trades[0].entry_price, 10.0, 1e-9, "A entry@next-open");
            near(r.trades[0].exit_price, 12.0, 1e-9, "A exit@next-open");
            near(r.trades[0].gross_ret, 0.20, 1e-9, "A gross=20%");
            near(r.trades[0].entry_shares, 10000, 1e-9, "A 100手=10000股");
            check(r.trades[0].is_win, "A win");
        }
        near(r.perf.win_rate, 1.0, 1e-9, "A win_rate=1");
    }

    // Case B：做空，价格上涨 → 亏
    {
        KLineSeries bars = { mk(1,10,10), mk(2,10,11), mk(3,11,12), mk(4,12,13), mk(5,13,14) };
        auto r = Run(bars, { Short(1), Sell(3) }, nocost);
        near(r.perf.terminal_nav, 0.80, 1e-9, "B short terminal=0.80 (-20%)");
        check(!r.trades.empty() && r.trades[0].is_short, "B is_short");
        near(r.perf.win_rate, 0.0, 1e-9, "B win_rate=0");
    }

    // Case C：半仓 0.5
    {
        KLineSeries bars = { mk(1,10,10), mk(2,10,11), mk(3,11,12) };
        auto r = Run(bars, { Weight(1, 0.5) }, nocost);
        near(r.bars[1].nav, 1.05, 1e-9, "C half-position nav=1.05");
        near(r.bars[1].shares, 5000, 1e-9, "C 50手=5000股");
    }

    // Case D：无信号
    {
        KLineSeries bars = { mk(1,10,10), mk(2,11,12), mk(3,9,10) };
        auto r = Run(bars, {}, nocost);
        near(r.perf.terminal_nav, 1.0, 1e-12, "D flat=1.0");
        check(r.trades.empty(), "D no trades");
    }

    // Case E：两笔回合，一胜一负
    {
        KLineSeries bars = { mk(1,10,10), mk(2,10,10), mk(3,10,10), mk(4,12,12),
                             mk(5,12,12), mk(6,11,11), mk(7,11,11) };
        auto r = Run(bars, { Buy(1), Sell(3), Buy(4), Sell(6) }, nocost);
        check(r.trades.size() == 2, "E two round-trips");
        near(r.perf.win_rate, 0.5, 1e-9, "E win_rate=0.5");
    }

    // Case F：最大回撤 50%
    {
        KLineSeries bars = { mk(1,10,10), mk(2,10,20), mk(3,20,10), mk(4,10,15) };
        auto r = Run(bars, { Buy(1) }, nocost);
        near(r.perf.max_drawdown, 0.5, 1e-6, "F mdd=50%");
        near(r.bars[2].nav, 1.0, 1e-6, "F trough nav=1.0");
    }

    // Case G：默认 A股费率，单笔买入手续费 + 整数手现金约束
    {
        KLineSeries bars = { mk(1,10,10), mk(2,10,11) };
        auto r = Run(bars, { Buy(1) }, BacktestConfig{});
        // 10万 @ 开盘10、含万2.6买费 → 最多 9900股(99手)；fee=9900*10*0.00026=25.74
        near(r.bars[1].shares, 9900, 1e-9, "G 整数手现金约束=9900股");
        near(r.perf.total_fee, 25.74, 0.01, "G buy fee≈25.74元");
    }

    // Case H：权重数组接口 RunWeights —— {1,1,0,0,0} 应等价于 Case A 的 Buy(1)/Sell(3)
    {
        KLineSeries bars = { mk(1,10,10), mk(2,10,11), mk(3,11,12), mk(4,12,13), mk(5,13,14) };
        std::vector<double> w = { 1.0, 1.0, 0.0, 0.0, 0.0 };   // bar0收盘定满仓→bar1开盘成交；bar2收盘平仓→bar3开盘
        auto r = RunWeights(bars, w, nocost);
        near(r.perf.terminal_nav, 1.20, 1e-9, "H RunWeights == CaseA terminal=1.20");
        check(r.trades.size() == 1, "H one round-trip");
        // 分数权重：全程半仓 → 满仓收益的一半（10→14，半仓 +20%）
        std::vector<double> half = { 0.5, 0.5, 0.5, 0.5, 0.5 };
        auto rh = RunWeights(bars, half, nocost);
        near(rh.bars[1].nav, 1.05, 1e-9, "H half-weight nav@bar1=1.05");
        near(rh.perf.terminal_nav, 1.20, 1e-6, "H half-weight terminal=1.20 (10→14 半仓+20%)");
    }

    printf("\n==== %s (failures=%d) ====\n", g_fail == 0 ? "ALL PASS" : "SOME FAILED", g_fail);
    return g_fail == 0 ? 0 : 1;
}
