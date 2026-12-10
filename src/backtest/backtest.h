#pragma once
// ============================================================
// backtest：通用单标的回测引擎（信号 → 订单 → 净值曲线 → 绩效）
// ------------------------------------------------------------
// 核心口径（务必对齐，避免未来函数）：
//   1) 信号在 bar i 收盘才「确认」。成交时机与价格由调用方的买卖规则（仿函数）决定：
//        • 规则返回 Order{exec_index=i,   price=close[i]}  → 当日收盘成交
//        • 规则返回 Order{exec_index=i+1, price=open[i+1]} → 次日开盘成交
//        • 止盈等盘中规则可返回 price=触发目标价（≥ open，避免跳空虚增）
//      引擎不认识「金叉/死叉/3%」这些策略概念，只按订单撮合。
//   2) 净值 nav[t] = cash + position × close[t]，初始 nav = 1.0；终值 = nav × 初始资金。
//   3) 信号语义 = 目标仓位权重 w∈[-max_leverage, +max_leverage]：
//        Buy()  → w=+1（做多满仓）    Sell() → w=0（平仓）
//        Short()→ w=-1（做空满仓）    Weight(w) → 任意分数/杠杆
//      allow_short=false 时负权重夹到 0（纯多头）。
//   4) 手续费 = A股口径（见 FeeConfig）：佣金(双边)+每笔最低+印花税(仅卖)+过户费(双边)。
//   5) 绩效公式对齐 src/py/evaluate.py：年化基数 252、Sharpe=mean/std·√252、
//      MDD=max(1-nav/cummax(nav))、Calmar=年化/|MDD|、terminal_nav。
// 数值：价格/净值/收益率用 double；时间戳用 int64（对齐 Bar）。
// 依赖：仅 KLineData.h（Bar / KLineSeries）。纯逻辑，无平台/渲染依赖。
// ============================================================
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "KLineData.h"   // Bar, KLineSeries（经 /I src/core 解析）

namespace backtest {

// 交易方向（信号动作）
enum class Action {
    Buy,     // 调到 +1（做多满仓）；已在多头则维持
    Sell,    // 调到  0（平仓）
    Short,   // 调到 -1（做空满仓）
    Weight,  // 直接调到指定目标权重 weight
};

// 一笔信号：在某根 bar 收盘确认（signal_time 落在该 bar），何时成交由规则决定。
struct Signal {
    int64_t signal_time = 0;   // 确认时刻，须能匹配到 K 线序列的 time
    Action  action      = Action::Buy;
    double  weight      = 1.0; // 仅 action==Weight 生效
};

// 便捷构造
inline Signal Buy(int64_t t)                { return Signal{t, Action::Buy,    1.0}; }
inline Signal Sell(int64_t t)               { return Signal{t, Action::Sell,   0.0}; }
inline Signal Short(int64_t t)              { return Signal{t, Action::Short, -1.0}; }
inline Signal Weight(int64_t t, double w)   { return Signal{t, Action::Weight, w}; }

// A股手续费模型：按成交金额（notional）比例计，另有每笔最低佣金。
struct FeeConfig {
    double commission_rate = 2.5e-4;  // 佣金，双边（万 2.5）
    double min_commission  = 5.0;     // 每笔最低佣金（元）
    double stamp_tax_rate  = 1.0e-3;  // 印花税，仅卖出（千 1）
    double transfer_rate   = 1.0e-5;  // 过户费，双边（沪深 0.001%）

    // 单边费率（不含每笔最低）：买 = 佣金+过户；卖 = 佣金+印花税+过户
    double BuyRate()  const { return commission_rate + transfer_rate; }
    double SellRate() const { return commission_rate + stamp_tax_rate + transfer_rate; }
};

// 旧接口遗留的成交时点；仅 Run / RunWeights 用它选默认规则，新接口不用。
enum class ExecMode { NextBarOpen, CurrentBarClose };

// 回测配置
struct BacktestConfig {
    double      initial_capital = 100'000.0;  // 初始资金（元），A股默认 10 万
    FeeConfig   fees;
    ExecMode    exec          = ExecMode::NextBarOpen;
    bool        allow_short   = true;         // false → 纯多头（负权重夹到 0）
    double      max_leverage  = 1.0;          // 目标权重绝对值上限
    double      risk_free     = 0.0;          // 年化无风险利率（夏普用）
    std::string symbol;                        // 股票代码（sh600000 / sz300750…），供规则判涨停
    std::string name;                          // 股票名称，含 ST 时涨停幅度 5%
    int         lot_size      = 100;          // 1 手 = 100 股；按真实价买整数手（A 股规则）。
                                              // 设 1 退化为可买任意股数（连续权重模型）。
};

// 逐 bar 结果（「每根 k 线回测和净值」）
struct BarResult {
    int64_t time      = 0;
    double  open      = 0.0;   // 不复权真实价
    double  close     = 0.0;   // 不复权真实价
    double  position  = 0.0;   // 收盘仓位权重 = shares×close / equity
    double  shares    = 0.0;   // 持股数（股，整数手；除权后按因子调整，可能非整手）
    double  cash      = 0.0;   // 收盘现金（元）
    double  equity    = 0.0;   // 收盘权益（元）= cash + shares×close
    double  nav       = 1.0;   // 净值 = equity / 初始资金
    double  ret       = 0.0;   // 本 bar 净值收益率（相对上一 bar）
    double  drawdown  = 0.0;   // 相对历史峰值回撤（正数 0~1）
    int     executed  = 0;     // 本 bar 是否成交
};

// 平仓原因（元数据，不参与撮合决策）
enum class ExitReason { Signal, TakeProfit, StopLoss, Scheduled, ForceClose };

// 一笔回合交易（round-trip）：一次「持仓方向」的建立到平掉/反手
struct Trade {
    int     entry_index = -1;
    int64_t entry_time  = 0;
    double  entry_price = 0.0;   // 不复权真实成交价
    double  entry_shares= 0.0;   // 建仓股数
    int     exit_index  = -1;
    int64_t exit_time   = 0;
    double  exit_price  = 0.0;
    double  gross_ret   = 0.0;   // 毛收益率（价格变动 × 方向）
    double  fee         = 0.0;   // 本回合双边手续费（元）
    double  pnl         = 0.0;   // 净盈亏（元）
    double  net_ret     = 0.0;   // 净收益率 = pnl / 建仓投入
    int     bars_held   = 0;
    bool    is_short    = false;
    bool    is_win      = false;
    ExitReason exit_reason = ExitReason::Signal;
};

// 绩效汇总
struct Performance {
    double annual_return = 0.0;
    double annual_vol    = 0.0;
    double sharpe        = 0.0;
    double max_drawdown  = 0.0;   // 正数（0~1）
    double calmar        = 0.0;
    double win_rate      = 0.0;   // 盈利回合占比
    double profit_factor = 0.0;   // 总盈利 / 总亏损（无亏损时为 +inf 语义，用大数或 NaN）
    double expectancy    = 0.0;   // 平均每回合净收益
    double avg_win       = 0.0;
    double avg_loss      = 0.0;
    double terminal_nav  = 1.0;   // 期末净值
    double terminal_value= 0.0;   // 期末市值（元）= terminal_nav × initial_capital
    double total_fee     = 0.0;   // 手续费合计（元）
    double total_return  = 0.0;   // 区间总收益 = terminal_nav - 1
    int    n_trades      = 0;
    int    n_wins        = 0;
    int    n_losses      = 0;
    int    n_bars        = 0;
};

// 回测结果
struct BacktestResult {
    std::vector<BarResult> bars;
    std::vector<Trade>     trades;
    Performance            perf;
    bool                   ok    = false;
    std::string            error;
};

// ============================================================
// 规则接口：买入/卖出规则都是函数对象，实现 operator()(const RuleContext&) -> optional<Order>
// 引擎不认识策略；「3%」「收盘价」全部是规则对象自己的状态/决策。
// ============================================================

// 引擎唯一认识的交易指令
struct Order {
    int    exec_index    = 0;      // 在哪根 bar 成交
    double price         = 0.0;    // 成交价（规则自己算）
    double target_weight = 0.0;    // 成交后调到什么仓位
    int    priority      = 0;      // 同 bar 多单的先后，小者先（平仓给负、开仓给 0）
    bool   at_open       = false;  // 是否为开盘成交（供同 bar 止盈判断用）
    ExitReason reason    = ExitReason::Signal;
};

// 每根 bar 传给规则的上下文（规则只能读，不能改账户）
struct RuleContext {
    const KLineSeries& bars;
    const std::vector<double>& targets;  // 每根 bar 的信号目标权重，无信号为 NaN
    const std::string& symbol;           // 股票代码，供规则判涨停
    const std::string& name;             // 股票名称，含 ST 时涨停幅度 5%
    int    index;              // 当前成交 bar（规则在此判断能否成交）
    bool   has_signal;         // 本 bar 是否有外部信号确认
    double signal_weight;      // 本 bar 信号目标权重（无信号时无意义）
    bool   has_next;           // 是否存在下一根 bar
    double next_open;          // 下一根开盘价（无下一根时无意义）
    double cash;               // 当前现金（元）
    double shares;             // 当前持股（已含除权调整）
    double equity;             // cash + shares × close[i]
    double nav;                // equity / 初始资金
    bool   has_position;       // 是否持仓
    double entry_price;        // 建仓成交价
    int    entry_index;        // 建仓 bar 索引
    bool   entry_at_open;      // 建仓是否发生在开盘
    bool   is_short;           // 当前是否空头

    bool HasSignalAt(int i) const {
        return i >= 0 && i < static_cast<int>(targets.size()) && std::isfinite(targets[i]);
    }
    double SignalWeightAt(int i) const { return HasSignalAt(i) ? targets[i] : 0.0; }
};

// 空规则：只配一侧规则时用（如仅自定义卖出）
struct NoRule {
    std::optional<Order> operator()(const RuleContext&) const { return std::nullopt; }
};

// 限价单能否在当日 [low, high] 区间内成交
inline bool PriceTouched(const Bar& b, double price) {
    return price >= static_cast<double>(b.low) - 1e-9 && price <= static_cast<double>(b.high) + 1e-9;
}

inline double TrueRange(const KLineSeries& bars, int i) {
    const Bar& b = bars[i];
    const double pc = static_cast<double>(bars[i - 1].close);
    return std::max({static_cast<double>(b.high) - static_cast<double>(b.low),
                     std::fabs(static_cast<double>(b.high) - pc),
                     std::fabs(static_cast<double>(b.low) - pc)});
}

// ATR(period)：Wilder 平滑，首期用简单均值；返回截至 index（含）的 ATR
inline double AtrAt(const KLineSeries& bars, int index, int period) {
    if (period <= 0 || index <= 0 || index >= static_cast<int>(bars.size())) return 0.0;
    const int p = std::min(period, index);
    double sum = 0.0;
    for (int i = 1; i <= p; ++i) sum += TrueRange(bars, i);
    double atr = sum / p;
    for (int i = p + 1; i <= index; ++i) atr = (atr * (p - 1) + TrueRange(bars, i)) / p;
    return atr;
}

// ============ 买入规则 ============

// 买1：信号当日收盘价买
struct CurrentCloseBuyRule {
    std::optional<Order> operator()(const RuleContext& ctx) const {
        if (!ctx.has_signal || ctx.signal_weight <= 0.0 || ctx.has_position)
            return std::nullopt;
        return Order{ctx.index, static_cast<double>(ctx.bars[ctx.index].close),
                     ctx.signal_weight, 0, false, ExitReason::Signal};
    }
};

// 买2：信号次日开盘价买（MACD 金叉口径）
struct NextBarOpenBuyRule {
    std::optional<Order> operator()(const RuleContext& ctx) const {
        const int sig = ctx.index - 1;
        if (ctx.has_position || !ctx.HasSignalAt(sig) || ctx.SignalWeightAt(sig) <= 0.0)
            return std::nullopt;
        return Order{ctx.index, static_cast<double>(ctx.bars[ctx.index].open),
                     ctx.SignalWeightAt(sig), 0, true, ExitReason::Signal};
    }
};

// 买3：信号次日，以开盘价下浮 discount 挂限价买单（如 0.005 = 低 0.5 个点）
struct NextOpenDiscountBuyRule {
    double discount;
    explicit NextOpenDiscountBuyRule(double d) : discount(d) {}

    std::optional<Order> operator()(const RuleContext& ctx) const {
        const int sig = ctx.index - 1;
        if (ctx.has_position || !ctx.HasSignalAt(sig) || ctx.SignalWeightAt(sig) <= 0.0)
            return std::nullopt;
        const Bar& b = ctx.bars[ctx.index];
        const double px = static_cast<double>(b.open) * (1.0 - discount);
        if (!PriceTouched(b, px)) return std::nullopt;   // 当日最低价没到，挂单不成交
        return Order{ctx.index, px, ctx.SignalWeightAt(sig), 0, false, ExitReason::Signal};
    }
};

// 买4：信号次日，以「开盘价代替当日收盘价」计算 MA5，限价买在 MA5 位置。
// MA5 = (close[t-4]+close[t-3]+close[t-2]+close[t-1]+open[t]) / 5
struct Ma5OpenProxyBuyRule {
    std::optional<Order> operator()(const RuleContext& ctx) const {
        const int sig = ctx.index - 1;
        if (ctx.has_position || ctx.index < 4 || !ctx.HasSignalAt(sig) || ctx.SignalWeightAt(sig) <= 0.0)
            return std::nullopt;
        const KLineSeries& b = ctx.bars;
        const int t = ctx.index;
        const double ma5 = (static_cast<double>(b[t-4].close) + static_cast<double>(b[t-3].close)
                          + static_cast<double>(b[t-2].close) + static_cast<double>(b[t-1].close)
                          + static_cast<double>(b[t].open)) / 5.0;
        if (!PriceTouched(b[t], ma5)) return std::nullopt;
        return Order{t, ma5, ctx.SignalWeightAt(sig), 0, false, ExitReason::Signal};
    }
};

// ============ 卖出规则 ============

// 卖1：信号当日收盘价卖
struct CurrentCloseSellRule {
    std::optional<Order> operator()(const RuleContext& ctx) const {
        if (!ctx.has_signal || ctx.signal_weight > 0.0 || !ctx.has_position)
            return std::nullopt;
        return Order{ctx.index, static_cast<double>(ctx.bars[ctx.index].close),
                     0.0, -1, false, ExitReason::Signal};
    }
};

// 卖2：信号次日开盘价卖（MACD 死叉口径）
struct NextBarOpenSellRule {
    std::optional<Order> operator()(const RuleContext& ctx) const {
        const int sig = ctx.index - 1;
        if (!ctx.has_position || !ctx.HasSignalAt(sig) || ctx.SignalWeightAt(sig) > 0.0)
            return std::nullopt;
        return Order{ctx.index, static_cast<double>(ctx.bars[ctx.index].open),
                     0.0, -1, true, ExitReason::Signal};
    }
};

// 卖3：止盈。买入后第 start_day~end_day 根 bar，最高价必须超过 (pct+extra)
// 才能以目标价 pct 成交。默认 pct=0.03、extra=0.001、第 2~3 根（index 差 1~2）。
struct TakeProfitSellRule {
    double pct;
    double extra;
    int    start_day;
    int    end_day;
    TakeProfitSellRule(double pct_ = 0.03, double extra_ = 0.001,
                       int start_day_ = 1, int end_day_ = 2)
        : pct(pct_), extra(extra_), start_day(start_day_), end_day(end_day_) {}

    std::optional<Order> operator()(const RuleContext& ctx) const {
        if (!ctx.has_position || ctx.is_short) return std::nullopt;
        const int day = ctx.index - ctx.entry_index;
        if (day < start_day || day > end_day) return std::nullopt;
        const double trigger = ctx.entry_price * (1.0 + pct + extra);
        if (static_cast<double>(ctx.bars[ctx.index].high) < trigger) return std::nullopt;
        return Order{ctx.index, ctx.entry_price * (1.0 + pct), 0.0, -10, false, ExitReason::TakeProfit};
    }
};

// 卖4：买入后收盘价亏损 pct（默认 5%）即卖，按当日收盘价成交
struct StopLossCloseSellRule {
    double pct;
    explicit StopLossCloseSellRule(double pct_ = 0.05) : pct(pct_) {}

    std::optional<Order> operator()(const RuleContext& ctx) const {
        if (!ctx.has_position || ctx.is_short || ctx.index <= ctx.entry_index) return std::nullopt;
        const double stop = ctx.entry_price * (1.0 - pct);
        const double close = static_cast<double>(ctx.bars[ctx.index].close);
        if (close > stop) return std::nullopt;
        return Order{ctx.index, close, 0.0, -10, false, ExitReason::StopLoss};
    }
};

// 卖5：移动止损 —— 持仓期间最高价 - mult×ATR(period)（默认 14 日、2 倍）。
// low 触及止损价成交；跳空低开时按开盘价成交（不虚增卖出价）。
struct AtrTrailingStopSellRule {
    int    period;
    double mult;
    AtrTrailingStopSellRule(int period_ = 14, double mult_ = 2.0) : period(period_), mult(mult_) {}

    std::optional<Order> operator()(const RuleContext& ctx) const {
        if (!ctx.has_position || ctx.is_short || ctx.index <= ctx.entry_index) return std::nullopt;
        double highest = 0.0;
        for (int i = ctx.entry_index; i <= ctx.index; ++i)
            highest = std::max(highest, static_cast<double>(ctx.bars[i].high));
        const double atr = AtrAt(ctx.bars, ctx.index, period);
        if (!(atr > 0.0)) return std::nullopt;
        const double stop = highest - mult * atr;
        const Bar& b = ctx.bars[ctx.index];
        if (static_cast<double>(b.low) > stop) return std::nullopt;
        const double px = std::min(static_cast<double>(b.open), stop);
        return Order{ctx.index, px, 0.0, -10, false, ExitReason::StopLoss};
    }
};

// DBLVFLAG 口径的涨停幅度：ST 5%、创业板(代码 3 开头)/科创板(688) 20%、其余 10%
inline double ZtRate(const std::string& symbol, const std::string& name) {
    if (name.find("ST") != std::string::npos) return 0.05;
    std::string code = symbol;
    const auto p = code.find_first_of("0123456789");
    if (p != std::string::npos) code = code.substr(p);
    if (!code.empty() && code[0] == '3') return 0.20;
    if (code.rfind("688", 0) == 0) return 0.20;
    return 0.10;
}

// ZTPRICE(C, rate)：按分四舍五入的涨停价（与 ZTFLAG 的 ZTPRICE 一致）。
// 全程只用当前这套复权数据：前复权回测就都用前复权，后复权就都用后复权。
// 复权因子会把价格乘出小数尾巴（如 12.154648），基价与收盘都先对齐到分再套 ZTPRICE。
inline double ZtPrice(double prev_close, double rate) {
    const double base = std::floor(prev_close * 100.0 + 0.5) / 100.0;
    return std::floor(base * (1.0 + rate) * 100.0 + 0.5) / 100.0;
}

// 买5：当日倍量突破 —— 买入日就是倍量日，当日收盘价买。
//   V(t)/V(t-1) ∈ [vmin, vmax]，C(t)/C(t-1) - 1 ≥ min_gain；
//   涨停/炸板用 DBLVFLAG 的 ZTPRICE 口径（基价 C(t-1)，按代码自动判定 5%/10%/20%）；
//   不要求后续横住/缩量确认。参数默认按 DBLVFLAG：min_gain=3.5%，VMIN=1.4，VMAX=12。
struct VolumeBreakoutBuyRule {
    double min_gain;
    double vmin;
    double vmax;
    VolumeBreakoutBuyRule(double min_gain_ = 0.035, double vmin_ = 1.4, double vmax_ = 12.0)
        : min_gain(min_gain_), vmin(vmin_), vmax(vmax_) {}

    std::optional<Order> operator()(const RuleContext& ctx) const {
        const int t = ctx.index;
        if (t < 1 || ctx.has_position) return std::nullopt;
        const KLineSeries& b = ctx.bars;
        const Bar& cur = b[t];
        const Bar& prev = b[t-1];

        const double pc = static_cast<double>(prev.close);
        const double cc = static_cast<double>(cur.close);
        if (!(pc > 0.0) || !(prev.volume > 0.0)) return std::nullopt;

        const double vr = cur.volume / prev.volume;
        if (vr < vmin || vr > vmax) return std::nullopt;
        if (cc / pc - 1.0 < min_gain) return std::nullopt;
        // DBLVFLAG：倍量当日必须收阳（IS_UP := C >= O）。仅按相对昨收的涨幅判断，
        // 会把高开低走、实体为阴但仍上涨的 K 线误当信号。
        if (cc < static_cast<double>(cur.open)) return std::nullopt;

        // ZTFLAG 口径：涨停价 = ZTPRICE(昨收, 幅度)，按分四舍五入保留 2 位小数；
        // 收盘也按分对齐（Bar 存 float，17.33f 实为 17.3299999，须对齐到分才能与 ZTPRICE 相等）。
        // 收盘 == 涨停价即封板 -> 买不到 -> 排除；盘中摸板但收盘未封住的炸板票照常买。
        const double zt = ZtPrice(pc, ZtRate(ctx.symbol, ctx.name));
        const double cc_cent = std::floor(cc * 100.0 + 0.5) / 100.0;
        if (cc_cent >= zt - 1e-9) return std::nullopt;

        return Order{t, cc, 1.0, 0, false, ExitReason::Signal};
    }
};

// 卖6：两日持仓退出 —— 买入后第 2 根：最高价（或开盘价）相对买入价 ≥ pct+extra
// 则止盈卖出；若未触发则继续持有。第 3 根：先按同样条件止盈，否则尾盘无条件卖出。
// 「开盘已超过阈值」按开盘价成交，避免用目标价虚增收益。
struct TwoDayTakeProfitExitRule {
    double pct;
    double extra;
    TwoDayTakeProfitExitRule(double pct_ = 0.03, double extra_ = 0.001) : pct(pct_), extra(extra_) {}

    std::optional<Order> operator()(const RuleContext& ctx) const {
        if (!ctx.has_position || ctx.is_short) return std::nullopt;
        const int day = ctx.index - ctx.entry_index;
        if (day != 1 && day != 2) return std::nullopt;

        const Bar& b = ctx.bars[ctx.index];
        const double trigger = ctx.entry_price * (1.0 + pct + extra);
        const double open = static_cast<double>(b.open);
        if (open >= trigger)
            return Order{ctx.index, open, 0.0, -10, true, ExitReason::TakeProfit};
        if (static_cast<double>(b.high) >= trigger)
            return Order{ctx.index, ctx.entry_price * (1.0 + pct), 0.0, -10, false, ExitReason::TakeProfit};
        if (day == 2)
            return Order{ctx.index, static_cast<double>(b.close), 0.0, -10, false, ExitReason::Scheduled};
        return std::nullopt;
    }
};

// 组合器：同侧多条规则时取第一条返回的订单（如「信号卖 或 3%止盈卖」）
template <typename... Rules>
struct AnyOfRules {
    std::tuple<Rules...> rules;
    explicit AnyOfRules(Rules... rs) : rules(std::move(rs)...) {}

    std::optional<Order> operator()(const RuleContext& ctx) const {
        std::optional<Order> out;
        std::apply([&](const auto&... r) {
            auto try_one = [&](const auto& rule) { if (!out) out = rule(ctx); };
            (try_one(r), ...);
        }, rules);
        return out;
    }
};

// 旧接口默认规则：任何目标权重变化都按 cfg.exec 指定的时点成交（兼容原 Run/RunWeights）
template <ExecMode Mode>
struct LegacyWeightRule {
    std::optional<Order> operator()(const RuleContext& ctx) const {
        if (!ctx.has_signal) return std::nullopt;
        Order od;
        od.target_weight = ctx.signal_weight;
        if constexpr (Mode == ExecMode::NextBarOpen) {
            if (!ctx.has_next) return std::nullopt;
            od.exec_index = ctx.index + 1; od.price = ctx.next_open; od.at_open = true;
        } else {
            od.exec_index = ctx.index; od.price = ctx.bars[ctx.index].close;
        }
        return od;
    }
};

// 把信号映射为每根 bar 的目标权重；无信号的 bar 为 NaN。供引擎与自测复用。
std::vector<double> ResolveSignalTargets(const KLineSeries& bars,
                                         const std::vector<Signal>& signals,
                                         const BacktestConfig& cfg);

// 把权重序列映射为「变化点」目标权重；其余 bar 为 NaN。供引擎与自测复用。
std::vector<double> WeightsToTargets(const KLineSeries& bars,
                                     const std::vector<double>& weights,
                                     const BacktestConfig& cfg);

// ============================================================
// 模板引擎：定义在头文件，规则对象按值传入，调用点可内联。
// ============================================================
Performance ComputePerformance(const std::vector<BarResult>& bars,
                               const std::vector<Trade>& trades,
                               const BacktestConfig& cfg,
                               double total_fee);

template <typename BuyRule, typename SellRule>
BacktestResult RunRulesImpl(const KLineSeries& bars,
                            const std::vector<double>& targets,
                            const BacktestConfig& cfg,
                            BuyRule buy_rule,
                            SellRule sell_rule,
                            const std::vector<double>& adj_factor) {
    BacktestResult res;
    const int n = static_cast<int>(bars.size());
    if (n == 0) { res.error = "empty bars"; return res; }
    const bool use_factor = (adj_factor.size() == bars.size());
    const int  lot = cfg.lot_size > 0 ? cfg.lot_size : 1;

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
    bool    entry_at_open = false;

    std::vector<Order> pending;   // 已下达、尚未到成交 bar 的订单
    res.bars.reserve(n);

    auto execute = [&](const Order& od) -> bool {
        const int t = od.exec_index;
        const double exec_px = od.price;
        if (!(exec_px > 0.0) || !std::isfinite(exec_px)) return false;
        const double target = od.target_weight;
        const double equity_open = cash + shares * exec_px;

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
        if (std::fabs(delta) * exec_px <= 1.0) return false;   // 不足 1 股不下单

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
            tr.exit_index  = t;           tr.exit_time  = bars[t].time;
            tr.exit_price  = exec_px;     tr.is_short   = rt_short;
            tr.exit_reason = od.reason;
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
            rt_open       = true;
            entry_index   = t; entry_time = bars[t].time;
            entry_price   = exec_px; entry_shares = std::fabs(target_shares);
            rt_short      = (target_shares < 0);
            entry_at_open = od.at_open;
            entry_fee_paid = fee_open;
            entry_cost  = rt_short ? (entry_shares * exec_px - fee_open)   // 卖出净得
                                   : (entry_shares * exec_px + fee_open);  // 买入投入(含费)
        }

        cash   -= delta * exec_px + fee;
        shares  = target_shares;
        return true;
    };

    for (int t = 0; t < n; ++t) {
        const Bar& b = bars[t];

        // (a) 除权除息调整：按后复权因子比值调整持股数，消除原始价跳空
        if (use_factor && t > 0 && adj_factor[t - 1] > 0.0) {
            const double ratio = adj_factor[t] / adj_factor[t - 1];
            if (ratio != 1.0) shares *= ratio;
        }

        // (b) 执行此前已下达、今日到点的订单（平仓优先于开仓）
        std::vector<Order> todo;
        for (auto it = pending.begin(); it != pending.end(); ) {
            if (it->exec_index <= t) { todo.push_back(*it); it = pending.erase(it); }
            else ++it;
        }
        std::stable_sort(todo.begin(), todo.end(),
                         [](const Order& a, const Order& b) { return a.priority < b.priority; });
        bool executed_this_bar = false;
        for (const Order& od : todo) executed_this_bar |= execute(od);

        // (c) 本 bar 收盘确认信号 → 调用买入/卖出规则（同一账户快照上决策）
        const bool has_signal = (t < static_cast<int>(targets.size())) && std::isfinite(targets[t]);
        const double equity_now = cash + shares * b.close;
        RuleContext ctx{bars, targets, cfg.symbol, cfg.name,
                        t, has_signal, has_signal ? targets[t] : 0.0,
                        t + 1 < n, t + 1 < n ? bars[t + 1].open : 0.0,
                        cash, shares, equity_now,
                        cfg.initial_capital > 0 ? equity_now / cfg.initial_capital : 1.0,
                        std::fabs(shares) > 1e-9,
                        entry_price, entry_index, entry_at_open, rt_short};

        std::vector<Order> now_orders;
        auto collect = [&](std::optional<Order> o) {
            if (!o) return;
            if (o->exec_index == t) now_orders.push_back(*o);
            else pending.push_back(*o);
        };
        collect(buy_rule(ctx));
        collect(sell_rule(ctx));
        std::stable_sort(now_orders.begin(), now_orders.end(),
                         [](const Order& a, const Order& b) { return a.priority < b.priority; });
        for (const Order& od : now_orders) executed_this_bar |= execute(od);

        // (d) 收盘估值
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
    if (rt_open) {
        Trade tr;
        tr.entry_index = entry_index; tr.entry_time = entry_time;
        tr.entry_price = entry_price; tr.entry_shares = entry_shares;
        tr.exit_index  = n - 1;       tr.exit_time  = bars[n - 1].time;
        tr.exit_price  = bars[n - 1].close; tr.is_short = rt_short;
        tr.exit_reason = ExitReason::ForceClose;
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

// 规则化入口：signals（时间戳信号）+ 买入仿函数 + 卖出仿函数，可任意组合。
template <typename BuyRule, typename SellRule>
BacktestResult RunWithRules(const KLineSeries& bars,
                            const std::vector<Signal>& signals,
                            const BacktestConfig& cfg,
                            BuyRule buy_rule,
                            SellRule sell_rule,
                            const std::vector<double>& adj_factor = {}) {
    return RunRulesImpl(bars, ResolveSignalTargets(bars, signals, cfg), cfg,
                        buy_rule, sell_rule, adj_factor);
}

// 权重序列 + 规则：weights[i] 为 bar i 收盘决定的目标仓位，只在变化时视为信号。
template <typename BuyRule, typename SellRule>
BacktestResult RunWeightsWithRules(const KLineSeries& bars,
                                   const std::vector<double>& weights,
                                   const BacktestConfig& cfg,
                                   BuyRule buy_rule,
                                   SellRule sell_rule,
                                   const std::vector<double>& adj_factor = {}) {
    return RunRulesImpl(bars, WeightsToTargets(bars, weights, cfg), cfg,
                        buy_rule, sell_rule, adj_factor);
}

// 旧入口：签名与口径完全不变，内部适配为默认规则。
BacktestResult Run(const KLineSeries& bars,
                   const std::vector<Signal>& signals,
                   const BacktestConfig& cfg = BacktestConfig{},
                   const std::vector<double>& adj_factor = {});

BacktestResult RunWeights(const KLineSeries& bars,
                          const std::vector<double>& weights,
                          const BacktestConfig& cfg = BacktestConfig{},
                          const std::vector<double>& adj_factor = {});

// 由逐 bar 结果 + 回合交易汇总绩效（年化基数 252，公式对齐 py/evaluate.py）。
Performance ComputePerformance(const std::vector<BarResult>& bars,
                               const std::vector<Trade>& trades,
                               const BacktestConfig& cfg,
                               double total_fee);

// 把信号时间映射为「成交 bar 索引」列表（NextBarOpen：确认位 i → 成交 i+1）。
// 供旧代码/自测复用。返回 (exec_index, target_weight)，按 exec_index 升序、同索引后者覆盖前者。
std::vector<std::pair<int, double>> ResolveSignals(const KLineSeries& bars,
                                                   const std::vector<Signal>& signals,
                                                   const BacktestConfig& cfg);

}  // namespace backtest
