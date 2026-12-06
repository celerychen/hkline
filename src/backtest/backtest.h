#pragma once
// ============================================================
// backtest：通用单标的回测引擎（信号 → 净值曲线 → 绩效）
// ------------------------------------------------------------
// 核心口径（务必对齐，避免未来函数）：
//   1) 信号在 bar i 收盘才「确认」，实际成交在 bar i+1 的「开盘价」（NextBarOpen，默认）。
//      即：signal_time 二分定位到「≤它的最后一根 bar i」，成交落在 i+1.open。
//      最后一个 bar 上确认的信号没有下一根 → 不成交（carry 到结束，忽略）。
//   2) 净值 nav[t] = cash + position × close[t]，初始 nav = 1.0；终值 = nav × 初始资金。
//   3) 信号语义 = 目标仓位权重 w∈[-max_leverage, +max_leverage]：
//        Buy()  → w=+1（做多满仓）    Sell() → w=0（平仓）
//        Short()→ w=-1（做空满仓）    Weight(w) → 任意分数/杠杆
//      引擎按「调到目标权重」下单，天然支持 多/空/半仓；long-only 只是其特例。
//      allow_short=false 时负权重夹到 0（纯多头）。
//   4) 手续费 = A股口径（见 FeeConfig）：佣金(双边)+每笔最低+印花税(仅卖)+过户费(双边)。
//   5) 绩效公式对齐 src/py/evaluate.py：年化基数 252、Sharpe=mean/std·√252、
//      MDD=max(1-nav/cummax(nav))、Calmar=年化/|MDD|、terminal_nav。
// 数值：价格/净值/收益率用 double；时间戳用 int64（对齐 Bar）。
// 依赖：仅 KLineData.h（Bar / KLineSeries）。纯逻辑，无平台/渲染依赖。
// ============================================================
#include <cstdint>
#include <vector>
#include <string>

#include "KLineData.h"   // Bar, KLineSeries（经 /I src/core 解析）

namespace backtest {

// 交易方向（信号动作）
enum class Action {
    Buy,     // 调到 +1（做多满仓）；已在多头则维持
    Sell,    // 调到  0（平仓）
    Short,   // 调到 -1（做空满仓）
    Weight,  // 直接调到指定目标权重 weight
};

// 一笔信号：在某根 bar 收盘确认（signal_time 落在该 bar），下一根开盘成交。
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

// 成交时点
enum class ExecMode { NextBarOpen, CurrentBarClose };

// 回测配置
struct BacktestConfig {
    double      initial_capital = 100'000.0;  // 初始资金（元），A股默认 10 万
    FeeConfig   fees;
    ExecMode    exec          = ExecMode::NextBarOpen;
    bool        allow_short   = true;         // false → 纯多头（负权重夹到 0）
    double      max_leverage  = 1.0;          // 目标权重绝对值上限
    double      risk_free     = 0.0;          // 年化无风险利率（夏普用）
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
    int     executed  = 0;     // 本 bar 开盘是否成交
};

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
    std::vector<BarResult> bars;   // 与输入等长
    std::vector<Trade>     trades;
    Performance            perf;
    bool                   ok    = false;
    std::string            error;
};

// 主入口。bars 传入**成交/估值用的价格序列**（升序），signals 内部按时间排序、同刻后者为准。
//
// 复权基准（由调用方决定传哪套 bars + 是否给 adj_factor）——三种都要支持：
//   • 不复权(真实价)：bars=原始价，adj_factor=后复权累计因子(与bars等长)。
//       引擎在除权日按 factor[t]/factor[t-1] 调整持股数，消除原始价跳空。
//       —— 整数手撮合只能用这套（或前复权），因为真实价的手数粒度才有意义。
//   • 前复权：bars=前复权价(现价=真实价，连续)，adj_factor 留空(已是连续序列，无需调整)。
//   • 后复权：bars=后复权价(连续)，adj_factor 留空。
//       ⚠ 后复权价被放大(可达数十倍)，若再开整数手，100股粒度占本金比例过大、
//         撮合舍入误差被放大 → 结果失真。后复权应配 lot_size=1(连续股数)。
//   三者用 lot_size=1 时期末净值应一致(同一总收益序列只差常数)；用整数手时
//   不复权≈前复权，后复权会偏离。
//
// 指标请另用后复权序列计算后把「信号时刻」传进来——引擎只按传入 bars 撮合与记账。
BacktestResult Run(const KLineSeries& bars,
                   const std::vector<Signal>& signals,
                   const BacktestConfig& cfg = BacktestConfig{},
                   const std::vector<double>& adj_factor = {});

// 权重序列模型（更通用）：weights 与 bars 等长，weights[i] = 第 i 根收盘决定的目标仓位权重
//   ∈ [-max_leverage, +max_leverage]（0=空仓，1=满多，-1=满空，0.3=三成…）。
// 执行沿用 next-bar-open：weights[i] 在 bar i+1 开盘成交；目标不变则不再平衡（不产生换手）。
// 这样"每一笔都带权重"，MACD 的 0/1 只是它的一个特例。
BacktestResult RunWeights(const KLineSeries& bars,
                          const std::vector<double>& weights,
                          const BacktestConfig& cfg = BacktestConfig{},
                          const std::vector<double>& adj_factor = {});

// 由逐 bar 结果 + 回合交易汇总绩效（年化基数 252，公式对齐 py/evaluate.py）。
// total_fee 为区间手续费合计（元）。公开以便自测直接校验。
Performance ComputePerformance(const std::vector<BarResult>& bars,
                               const std::vector<Trade>& trades,
                               const BacktestConfig& cfg,
                               double total_fee);

// 把信号时间映射为「成交 bar 索引」列表（NextBarOpen：确认位 i → 成交 i+1）。
// 供引擎与自测复用。返回 (exec_index, target_weight)，按 exec_index 升序、同索引后者覆盖前者。
std::vector<std::pair<int, double>> ResolveSignals(const KLineSeries& bars,
                                                   const std::vector<Signal>& signals,
                                                   const BacktestConfig& cfg);

}  // namespace backtest
