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

    // Case I：规则1 —— 金叉次日开盘买、死叉次日开盘卖（buy/sell 两个仿函数）
    {
        KLineSeries bars = { mk(1,10,11), mk(2,12,13), mk(3,14,15), mk(4,16,17) };
        auto r = RunWithRules(bars, { Buy(1), Sell(3) }, nocost,
                              NextBarOpenBuyRule{}, NextBarOpenSellRule{});
        check(r.trades.size() == 1, "I one round-trip");
        if (!r.trades.empty()) {
            near(r.trades[0].entry_price, 12.0, 1e-9, "I buy@next-open=12");
            near(r.trades[0].exit_price,  16.0, 1e-9, "I sell@next-open=16");
            check(r.trades[0].exit_reason == ExitReason::Signal, "I exit reason=Signal");
        }
    }

    // Case J：规则2 —— 当日收盘买/卖；同一段数据必须与 Case I 的成交价不同
    {
        KLineSeries bars = { mk(1,10,11), mk(2,12,13), mk(3,14,15), mk(4,16,17) };
        auto r = RunWithRules(bars, { Buy(1), Sell(3) }, nocost,
                              CurrentCloseBuyRule{}, CurrentCloseSellRule{});
        check(r.trades.size() == 1, "J one round-trip");
        if (!r.trades.empty()) {
            near(r.trades[0].entry_price, 11.0, 1e-9, "J buy@signal-close=11");
            near(r.trades[0].exit_price,  15.0, 1e-9, "J sell@signal-close=15");
        }
    }

    // Case K：规则3 —— 3% 止盈，pct 是规则对象参数；换成 5% 必须不触发
    {
        Bar b0 = mk(1,10,10);
        Bar b1 = mk(2,10,10.2); b1.high = 10.4;      // high 触及 10.3 但不到 10.5
        Bar b2 = mk(3,10,9.8);
        KLineSeries bars = { b0, b1, b2 };
        auto r3 = RunWithRules(bars, { Buy(1) }, nocost,
                               CurrentCloseBuyRule{}, TakeProfitSellRule{0.03});
        check(r3.trades.size() == 1, "K pct=3% one round-trip");
        if (!r3.trades.empty()) {
            near(r3.trades[0].entry_price, 10.0, 1e-9, "K entry@close=10");
            near(r3.trades[0].exit_price,  10.3, 1e-9, "K take-profit@10.3");
            check(r3.trades[0].exit_reason == ExitReason::TakeProfit, "K exit reason=TakeProfit");
        }
        auto r5 = RunWithRules(bars, { Buy(1) }, nocost,
                               CurrentCloseBuyRule{}, TakeProfitSellRule{0.05});
        check(r5.trades.size() == 1, "K pct=5% one round-trip");
        if (!r5.trades.empty()) {
            near(r5.trades[0].exit_price, 9.8, 1e-6, "K pct=5% NOT triggered, force-close@9.8");
            check(r5.trades[0].exit_reason == ExitReason::ForceClose, "K exit reason=ForceClose");
        }
    }

    // Case L：自由组合 —— 次日开盘买 +（死叉次日开盘卖 或 3% 止盈卖）
    {
        Bar b0 = mk(1,10,10);
        Bar b1 = mk(2,10,10.5); b1.high = 10.4;
        KLineSeries bars = { b0, b1, mk(3,10.5,10.5), mk(4,10.5,10.5) };
        auto r = RunWithRules(bars, { Buy(1), Sell(3) }, nocost,
                              NextBarOpenBuyRule{},
                              AnyOfRules(NextBarOpenSellRule{}, TakeProfitSellRule{0.03}));
        check(r.trades.size() == 1, "L combined one round-trip");
        if (!r.trades.empty()) {
            near(r.trades[0].entry_price, 10.0, 1e-9, "L buy@next-open=10");
            near(r.trades[0].exit_price,  10.3, 1e-9, "L take-profit wins over signal exit");
            check(r.trades[0].exit_reason == ExitReason::TakeProfit, "L exit reason=TakeProfit");
        }
        // 只留信号卖：同一段数据应从次日开盘 10.5 卖出，证明组合器可控
        auto r2 = RunWithRules(bars, { Buy(1), Sell(3) }, nocost,
                               NextBarOpenBuyRule{}, NextBarOpenSellRule{});
        if (!r2.trades.empty())
            near(r2.trades[0].exit_price, 10.5, 1e-9, "L signal-only exit@next-open=10.5");
    }

    // Case K2：止盈窗口只在买入后第2~3根有效，第4根再高也不卖
    {
        Bar c0 = mk(1,10,10), c1 = mk(2,10,10), c2 = mk(3,10,10);
        Bar c3 = mk(4,10,10.5); c3.high = 11.0f;
        KLineSeries bars = { c0, c1, c2, c3 };
        auto r = RunWithRules(bars, { Buy(1) }, nocost,
                              CurrentCloseBuyRule{}, TakeProfitSellRule{0.03});
        check(r.trades.size() == 1, "K2 one round-trip");
        if (!r.trades.empty())
            check(r.trades[0].exit_reason == ExitReason::ForceClose,
                  "K2 day4 high>3.1%% but out of window -> no take-profit");
    }

    // Case M：买3 —— 次日开盘价低 0.5% 限价买；最低价没到则不成交
    {
        Bar b0 = mk(1,10,10);
        Bar b1 = mk(2,10,10); b1.high = 10.2f; b1.low = 9.9f;   // 触及 9.95
        KLineSeries bars = { b0, b1, mk(3,10,10) };
        auto r = RunWithRules(bars, { Buy(1) }, nocost,
                              NextOpenDiscountBuyRule{0.005}, NoRule{});
        check(r.trades.size() == 1, "M discount buy filled");
        if (!r.trades.empty()) near(r.trades[0].entry_price, 9.95, 1e-9, "M entry@open*0.995=9.95");

        Bar b1b = b1; b1b.low = 9.96f;                          // 差 0.01 不成交
        KLineSeries bars2 = { b0, b1b, mk(3,10,10) };
        auto r2 = RunWithRules(bars2, { Buy(1) }, nocost,
                               NextOpenDiscountBuyRule{0.005}, NoRule{});
        check(r2.trades.empty(), "M low above limit -> no fill");
    }

    // Case N：买4 —— 用次日开盘价代替当日收盘价算 MA5，限价买在 MA5
    {
        KLineSeries bars = { mk(1,10,10), mk(2,10,11), mk(3,11,12), mk(4,12,13) };
        Bar b4 = mk(5,13,14); b4.high = 14.5f; b4.low = 11.5f;  // MA5=11.8，触及
        bars.push_back(b4); bars.push_back(mk(6,14,15));
        auto r = RunWithRules(bars, { Buy(4) }, nocost, Ma5OpenProxyBuyRule{}, NoRule{});
        check(r.trades.size() == 1, "N MA5-proxy buy filled");
        if (!r.trades.empty()) near(r.trades[0].entry_price, 11.8, 1e-9,
                                    "N entry@MA5(10+11+12+13+open13)/5=11.8");

        Bar b4b = b4; b4b.low = 11.9f;                          // MA5 之下没到
        KLineSeries bars2 = { bars[0], bars[1], bars[2], bars[3], b4b, bars[5] };
        auto r2 = RunWithRules(bars2, { Buy(4) }, nocost, Ma5OpenProxyBuyRule{}, NoRule{});
        check(r2.trades.empty(), "N low above MA5 -> no fill");
    }

    // Case O：卖4 —— 收盘价亏损 5% 卖；pct 改成 2% 必须提前/不同价成交
    {
        Bar b0 = mk(1,10,10), b1 = mk(2,10,9.7), b2 = mk(3,9.7,9.0);
        KLineSeries bars = { b0, b1, b2 };
        auto r5 = RunWithRules(bars, { Buy(1) }, nocost,
                               CurrentCloseBuyRule{}, StopLossCloseSellRule{0.05});
        check(!r5.trades.empty(), "O pct=5% one trade");
        if (!r5.trades.empty()) {
            near(r5.trades[0].exit_price, 9.0, 1e-6, "O pct=5% exit@close=9.0");
            check(r5.trades[0].exit_reason == ExitReason::StopLoss, "O exit reason=StopLoss");
        }
        auto r2 = RunWithRules(bars, { Buy(1) }, nocost,
                               CurrentCloseBuyRule{}, StopLossCloseSellRule{0.02});
        check(!r2.trades.empty(), "O pct=2% one trade");
        if (!r2.trades.empty()) near(r2.trades[0].exit_price, 9.7, 1e-6,
                                     "O pct=2% exit earlier@9.7");
    }

    // Case P：卖5 —— 最高价 - 2×ATR 移动止损；倍数放大到 5 则不触发
    {
        KLineSeries bars = { mk(1,10,10) };
        for (int i = 2; i <= 15; ++i) {
            Bar b = mk(i,10.5,10.5); b.high = 11.0f; b.low = 10.0f; bars.push_back(b);
        }
        Bar drop = mk(16,9.5,8.2); drop.high = 9.6f; drop.low = 8.0f; bars.push_back(drop);
        auto r2 = RunWithRules(bars, { Buy(1) }, nocost,
                               CurrentCloseBuyRule{}, AtrTrailingStopSellRule{14, 2.0});
        check(r2.trades.size() == 1, "P ATR trailing one trade");
        if (!r2.trades.empty()) {
            near(r2.trades[0].exit_price, 11.0 - 2.0 * (15.5 / 14.0), 1e-6,
                 "P stop=highest11 - 2*ATR(15.5/14)");
            check(r2.trades[0].exit_reason == ExitReason::StopLoss, "P exit reason=StopLoss");
        }
        auto r5 = RunWithRules(bars, { Buy(1) }, nocost,
                               CurrentCloseBuyRule{}, AtrTrailingStopSellRule{14, 5.0});
        check(!r5.trades.empty(), "P mult=5 one trade");
        if (!r5.trades.empty()) {
            near(r5.trades[0].exit_price, 8.2, 1e-6, "P mult=5 not triggered, force-close@8.2");
            check(r5.trades[0].exit_reason == ExitReason::ForceClose, "P mult=5 reason=ForceClose");
        }
    }

    // Case Q：当日倍量买入 —— V(t)/V(t-1)∈[1.4,12]、涨幅≥3.5%、涨停/炸板不买，当日收盘买
    {
        BacktestConfig cfg = nocost; cfg.symbol = "sh600000"; cfg.name = "浦发银行";
        auto make = [](double vratio, double close, double high) {
            KLineSeries s(2);
            s[0] = mk(1,10,10);          s[0].volume = 1000;
            s[1] = mk(2,10,close);       s[1].high = high;
            s[1].volume = 1000 * vratio;
            return s;
        };
        auto bars = make(1.5, 10.4f, 10.4f);
        auto r = RunWithRules(bars, {}, cfg, VolumeBreakoutBuyRule{}, NoRule{});
        check(r.trades.size() == 1, "Q 当日倍量买入");
        if (!r.trades.empty()) near(r.trades[0].entry_price, 10.4, 1e-6, "Q entry@当日收盘=10.4");

        check(RunWithRules(make(1.3,10.4f,10.4f), {}, cfg,
                           VolumeBreakoutBuyRule{}, NoRule{}).trades.empty(),
              "Q 量比1.3 < 1.4 -> no buy");
        check(RunWithRules(make(13,10.4f,10.4f), {}, cfg,
                           VolumeBreakoutBuyRule{}, NoRule{}).trades.empty(),
              "Q 量比13 > 12 -> no buy");
        check(RunWithRules(make(1.5,10.34f,10.34f), {}, cfg,
                           VolumeBreakoutBuyRule{}, NoRule{}).trades.empty(),
              "Q 涨幅3.4% < 3.5% -> no buy");
        check(RunWithRules(make(1.5,11.0f,11.0f), {}, cfg,
                           VolumeBreakoutBuyRule{}, NoRule{}).trades.empty(),
              "Q 当日收盘涨停 -> no buy");
        check(RunWithRules(make(1.5,10.4f,11.0f), {}, cfg,
                           VolumeBreakoutBuyRule{}, NoRule{}).trades.size() == 1,
              "Q 当日盘中摸板未封住（炸板）-> buy");

        // 判别性：高开低走的阴线，相对昨收涨幅仍满足阈值，但当日实体为阴 -> 不买
        auto yin = make(1.5, 10.4f, 10.6f);   // O=10.6 > C=10.4；high=10.6 未涨停
        yin[1].open = 10.6f;
        check(RunWithRules(yin, {}, cfg, VolumeBreakoutBuyRule{}, NoRule{}).trades.empty(),
              "Q 倍量当日高开低走阴线 -> no buy");
        auto yang = yin; yang[1].open = 10.2f;   // 同一涨幅/量比，仅改为阳线
        check(RunWithRules(yang, {}, cfg, VolumeBreakoutBuyRule{}, NoRule{}).trades.size() == 1,
              "Q 同组数据改为阳线 -> buy");

        BacktestConfig cyb = nocost; cyb.symbol = "sz300750"; cyb.name = "宁德时代";
        auto cyb_bars = make(1.5,11.5f,11.5f);   // 20% 涨停制度：11.5 未到 12.0
        check(RunWithRules(cyb_bars, {}, cyb, VolumeBreakoutBuyRule{}, NoRule{}).trades.size() == 1,
              "Q 创业板 20% 涨停幅度按代码自动判定");
        check(RunWithRules(cyb_bars, {}, cfg, VolumeBreakoutBuyRule{}, NoRule{}).trades.empty(),
              "Q 同一组价格按主板 10% 判定则不买");

        // 判别性：真实封板数据，收盘 == ZTPRICE(昨收,20%) -> no buy
        // 网宿科技 2026-08-14：前收 14.44，ZTPRICE=17.33，收盘 17.33
        auto seal814 = make(1.5, 17.33f, 17.33f); seal814[0].close = 14.44f;
        check(RunWithRules(seal814, {}, cyb, VolumeBreakoutBuyRule{}, NoRule{}).trades.empty(),
              "Q 08-14 收盘=ZTPRICE封板 -> no buy");
        // 网宿科技 2026-07-08：原始前收 12.22 / 收盘 14.66，前复权因子 0.994652 后带小数尾巴
        // 前收 12.154648、收盘 14.581598；基价对齐到分 12.15 -> ZTPRICE=14.58，收盘对齐=14.58 -> 封板
        auto seal708 = make(1.5, 14.581598f, 14.581598f); seal708[0].close = 12.154648f;
        check(RunWithRules(seal708, {}, cyb, VolumeBreakoutBuyRule{}, NoRule{}).trades.empty(),
              "Q 07-08 前复权封板（基价带小数尾巴）-> no buy");
        // 同样前收，盘中摸板但收盘未封住（17.20 < 17.33）-> 炸板可买
        auto touch = make(1.5, 17.20f, 17.33f); touch[0].close = 14.44f;
        check(RunWithRules(touch, {}, cyb, VolumeBreakoutBuyRule{}, NoRule{}).trades.size() == 1,
              "Q 摸板但收盘未封住（炸板）-> buy");
    }

    // Case R：两日退出 —— 第2日未触发，第3日 high 触发 3% 止盈；否则尾盘无条件卖
    {
        KLineSeries b1 = { mk(1,10,10), mk(2,10,10.1), mk(3,10.1,10.2) };
        b1[2].high = 10.35f;
        auto r = RunWithRules(b1, { Buy(1) }, nocost,
                              CurrentCloseBuyRule{}, TwoDayTakeProfitExitRule{});
        check(r.trades.size() == 1, "R one trade");
        if (!r.trades.empty()) {
            near(r.trades[0].exit_price, 10.3, 1e-6, "R day3 high>=3.1%% -> exit@3%% = 10.3");
            check(r.trades[0].exit_reason == ExitReason::TakeProfit, "R exit reason=TakeProfit");
        }

        KLineSeries b2 = { mk(1,10,10), mk(2,10,10.1), mk(3,10.1,10.2) };
        b2[2].high = 10.2f;                     // 未触发
        auto r2 = RunWithRules(b2, { Buy(1) }, nocost,
                               CurrentCloseBuyRule{}, TwoDayTakeProfitExitRule{});
        check(r2.trades.size() == 1, "R scheduled one trade");
        if (!r2.trades.empty()) {
            near(r2.trades[0].exit_price, 10.2, 1e-6, "R day3 tail exit@close=10.2");
            check(r2.trades[0].exit_reason == ExitReason::Scheduled, "R exit reason=Scheduled");
        }

        KLineSeries b3 = { mk(1,10,10), mk(2,10.4,10.4), mk(3,10.4,10.4) };
        auto r3 = RunWithRules(b3, { Buy(1) }, nocost,
                               CurrentCloseBuyRule{}, TwoDayTakeProfitExitRule{});
        if (!r3.trades.empty()) near(r3.trades[0].exit_price, 10.4, 1e-6,
                                     "R day2 gap-up exit@open=10.4");
    }

    printf("\n==== %s (failures=%d) ====\n", g_fail == 0 ? "ALL PASS" : "SOME FAILED", g_fail);
    return g_fail == 0 ? 0 : 1;
}
