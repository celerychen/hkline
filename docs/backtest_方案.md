# 通用回测引擎方案（`src/backtest/`）

## 1. 目标与定位

一个**通用、单标的、事件驱动**的回测内核：输入 K 线序列（OHLC）+ 买卖信号（带时间），输出
逐 bar 净值曲线、逐笔回合交易、以及胜率 / 夏普 / 最大回撤 / 终值 / 手续费等绩效。

设计原则：
- **无未来函数**：信号在 bar 收盘确认，成交在**下一根 bar 的开盘价**（默认，可配）。
- **通用**：信号统一抽象为「目标仓位权重」，long-only 买卖状态机只是其特例；天然支持做空 / 半仓 / 杠杆。
- **口径对齐**：绩效公式与 `src/py/evaluate.py` 一致（年化基数 252、`Sharpe=mean/std·√252`），
  使 C++ 引擎与 Python 因子管线可对同一信号交叉验证。
- **零平台依赖**：只依赖 `src/core/KLineData.h`（`Bar`/`KLineSeries`），纯逻辑，可被 `kline.exe`、
  测试、未来 CLI/UI 共用。

代码：`src/backtest/backtest.h`（类型 + 声明）、`backtest.cpp`（信号解析 + 净值引擎 + 回合配对）、
`metrics.cpp`（绩效汇总）。自测：`build/tests/test_backtest.cpp` + `build/tests/build_backtest.bat`。

## 2. 数据与类型

```cpp
struct Signal { int64_t signal_time; Action action; double weight; };
// Action: Buy(→w=+1) / Sell(→w=0) / Short(→w=-1) / Weight(→w=weight)
// 便捷：Buy(t) Sell(t) Short(t) Weight(t,w)

struct FeeConfig {   // A股口径
  double commission_rate = 2.5e-4;  // 佣金(双边)
  double min_commission  = 5.0;     // 每笔最低(元)
  double stamp_tax_rate  = 1.0e-3;  // 印花税(仅卖)
  double transfer_rate   = 1.0e-5;  // 过户费(双边)
};  // BuyRate=佣金+过户; SellRate=佣金+印花税+过户

struct BacktestConfig {
  double initial_capital = 1e6; FeeConfig fees;
  ExecMode exec = NextBarOpen;  // 或 CurrentBarClose
  bool allow_short = true;      // false→纯多头(负权重夹到0)
  double max_leverage = 1.0;    // 目标权重绝对值上限
  double risk_free = 0.0;       // 夏普用
};
```

输出：
- `BarResult{ time, open, close, position, nav, ret, drawdown, executed }`（逐 bar，「每根 k 线回测和净值」）。
- `Trade{ entry/exit 的 index/time/price, entry_weight, gross_ret, fee, net_ret, pnl, bars_held, is_short, is_win }`。
- `Performance{ annual_return, annual_vol, sharpe, max_drawdown, calmar, win_rate, profit_factor,
  expectancy, avg_win, avg_loss, terminal_nav, terminal_value, total_fee, total_return, n_trades/wins/losses/bars }`。

## 3. 信号 → 成交时点（核心口径）

1. `signal_time` 用二分定位到「**最后一根 `time ≤ signal_time` 的 bar i**」——即信号在 bar i 收盘才可知。
2. 成交索引 `exec = i + 1`（`NextBarOpen`）或 `i`（`CurrentBarClose`）。
3. 成交在 `bars[exec].open`（`NextBarOpen`）。若 `exec` 越界（信号在最后一根确认）→ **不成交**（丢弃）。
4. 同一 `exec` bar 有多条信号 → 以**时间最新、列表靠后**者为准（`ResolveSignals` 去重）。
5. 信号列表内部按 `signal_time` 稳定排序，调用方无需预排序。

> 这样保证「买入/卖出真正执行在第二根 K 线的开盘价」，且不会用到信号 bar 之后的信息。

## 4. 仓位模型与净值记账（绝对元 + 整数手）

以**元**记账：`cash` 初始 = `initial_capital`（默认 10 万），`shares` 为股数，`equity = cash + shares × price`，
`nav = equity / initial_capital`。持仓由**目标权重 w** 驱动，撮合成**整数手**（`lot_size`=100 股，A 股规则）。

每个 bar t：
1. **除权除息调整**（仅当传入 `adj_factor`，即"不复权成交"模式）：`shares *= factor[t]/factor[t-1]`，
   把送转/分红的价格跳空折进持股数，使原始价序列下的权益仍等于总收益。
2. 若本 bar 开盘有待成交信号（目标权重 `w*`）：
   - `equity_open = cash + shares × open_t`；目标股数 `shares* = floor(w*·equity_open / (open_t·lot))·lot`（整数手）。
   - **净买入受现金约束**：`max_add = floor(cash / (open_t·(1+买费率)·lot))·lot`，需要买更多时封顶，绝不放大目标。
   - 名义额 `notional = |shares* − shares| × open_t`；按买/卖腿费率算 `fee`（含每笔最低，元）。
   - `cash −= (shares*−shares)·open_t + fee`；`shares = shares*`。
3. 收盘估值：`equity_t = cash + shares × close_t`；`nav_t = equity_t/capital`；`ret_t = nav_t/nav_{t-1}−1`；`drawdown_t=(peak−nav_t)/peak`。

- **做多** `w∈(0,1]`；**做空** `w<0`（`shares<0`、`cash>capital`，`equity=cash+shares×price` 对负持仓同样成立）；
  **半仓/杠杆** 由 `w` 与 `max_leverage` 控制；`lot_size=1` 退化为连续股数。
- 末根仍未平仓：按最后收盘**强平**计入回合（不再另收费）。
- **一致性不变量**：`Σ 各回合已实现盈亏 = 期末权益 − 初始资金`（自测/交叉验证均已核对到分）。

## 4b. 复权基准（不复权 / 前复权 / 后复权，三者都支持）

指标一律用**后复权**算（连续、无跳空）。成交/估值可用三种基准，由调用方决定传哪套 `bars` + 是否给 `adj_factor`：

| 基准 | 传入 bars | adj_factor | 整数手 | 说明 |
|---|---|---|---|---|
| 不复权(真实价) | 原始价 | 后复权累计因子 | ✅ 可用 | 引擎按因子调持股数消除除权跳空；手数粒度真实 |
| 前复权 | 前复权价(现价=真实价,连续) | 空 | ✅ 可用 | 已连续，无需调仓；现价真实，手数粒度合理 |
| 后复权 | 后复权价(连续) | 空 | ❌ 失真 | 价被放大数十倍，100股/手占本金比例过大，舍入误差爆炸 |

要点：
- **整数手必须配"真实价尺度"**（不复权 或 前复权）。后复权价下开整数手会得到偏离的结果（实测 sh600000：不复权/前复权/后复权连续 三者期末净值 0.9698/0.9678/0.9685 一致，而后复权+整数手跳到 1.0069）。
- 三种基准在 `lot_size=1`（连续股数）下**期末净值应一致**（同一总收益序列只差常数）——已实测 0.9690/0.9688/0.9685 收敛，证明引擎对基准是尺度不变的。
- 结论：A 股实盘口径推荐 **不复权(真实价)+因子调仓+整数手**，或等价的 **前复权+整数手**。

## 5. 手续费（A股完整模型）

单笔成交按方向计费（`notional` 为归一成交额，×初始资金为元）：
- 买入腿：`commission_rate + transfer_rate`
- 卖出腿：`commission_rate + stamp_tax_rate + transfer_rate`（含印花税）
- 每笔最低：`max(fee, min_commission)`（归一后比较）。

`total_fee`（元）逐笔累加，进 `Performance.total_fee`。

## 6. 回合交易（round-trip）与胜率

- 回合 = 一个「持仓方向」的建立到平掉/反手。空仓→持仓 开回合；持仓→空仓 或 多头↔空头 反手 关回合。
- 反手时成交名义额拆成「平旧腿 + 开新腿」，费用按各自权重占比分摊到对应回合。
- 每回合：`gross_ret = dir × (exit_price/entry_price − 1)`（dir=±1）；
  `net_ret = gross_ret − (entry_fee + exit_fee)/|entry_weight|`（净收益，含双边费）。
- `is_win = net_ret > 0`；`win_rate = 盈利回合 / 总回合`。

> 纯多头 `Buy→Sell` 时，回合 = 一次完整买卖，`net_ret` 即该笔扣费后收益，`win_rate` 直观。

## 7. 绩效公式（对齐 `src/py/evaluate.py`）

设逐 bar 收益 `r_t`（跳过首根），`N = n_bars − 1`，`nav` 为净值序列：

| 指标 | 公式 |
|---|---|
| 年化收益 | `terminal_nav^(252/N) − 1` |
| 年化波动 | `std(r) · √252`（样本，N−1） |
| 夏普 | `(mean(r)·252 − risk_free) / (std(r)·√252)` |
| 最大回撤 | `max_t (1 − nav_t / cummax(nav)_t)` |
| Calmar | `年化收益 / 最大回撤` |
| 胜率 | `盈利回合数 / 总回合数` |
| 盈亏比 | `Σ盈利净收益 / |Σ亏损净收益|` |
| 期望 | `Σ net_ret / 回合数` |
| 终值 | `terminal_nav × initial_capital`（元）；`terminal_nav` 为期末净值 |

年化基数 `252`（`TRADING_DAYS`）与 py 一致；分钟/其它周期同样按 bar 数外推（如需按自然日年化，
后续可在 `BacktestConfig` 加 `annualization_bars`）。

## 8. 用法示例

```cpp
#include "backtest.h"
using namespace backtest;

KLineSeries bars = ...;                       // 升序 OHLC（可来自 TdxDayLoader / min_cache）
std::vector<Signal> sig = { Buy(t0), Sell(t1), Buy(t2), Sell(t3) };

BacktestConfig cfg;                           // 默认：A股费率、NextBarOpen、允许做空、满仓
auto r = Run(bars, sig, cfg);
if (r.ok) {
    printf("终值净值=%.4f 夏普=%.2f 回撤=%.2f 胜率=%.2f 手续费=%.0f 回合=%d\n",
           r.perf.terminal_nav, r.perf.sharpe, r.perf.max_drawdown,
           r.perf.win_rate, r.perf.total_fee, r.perf.n_trades);
    for (auto& b : r.bars) { /* 逐 bar 净值/回撤，可喂给渲染 */ }
}
```

做空 / 半仓：`{ Short(t) }`、`{ Weight(t, 0.5) }`；纯多头：`cfg.allow_short=false`。

### 8b. 权重数组接口 `RunWeights`（更通用，"每一笔都带权重"）

不想用稀疏 Buy/Sell 事件时，直接传一根 bar 一个目标权重的数组（与 bars 等长）：

```cpp
std::vector<double> w(bars.size(), 0.0);
// 由任意策略逐 bar 给出目标仓位权重：0=空仓, 1=满多, -1=满空, 0.3=三成…
for (size_t i = 1; i < bars.size(); ++i)
    w[i] = my_signal(bars, i);            // 例：MACD 在多头区间给 1、否则 0；或连续打分

auto r = RunWeights(bars, w, cfg, adj_factor);   // 同样支持 不复权+因子 / 前复权 / 后复权
```

- 语义：`w[i]` = 第 i 根收盘决定的目标权重，**在 bar i+1 开盘成交**（沿用 next-bar-open）。
- **目标不变则不再平衡、不产生换手**（内部只在 `w[i]` 相对上次变化时下单）——避免每天无谓再平衡。
- `w` 会按 `allow_short` / `max_leverage` 夹取。
- 满仓 Buy/Sell 只是 `w∈{0,1}` 的特例；连续打分、半仓、杠杆、做空都是同一个接口。
- 自测 Case H 验证：`RunWeights({1,1,0,0,0})` 与 `Run({Buy,Sell})` 期末净值一致（1.20）。

## 9. 自测（`build/tests/test_backtest.cpp`）

合成 OHLC + 手算校验，覆盖：
- next-bar-open 成交时点（买/卖成交价 = 信号 bar 的下一根开盘）；
- A股双边手续费与 `total_fee`；
- 净值曲线、终值；
- 胜率（1 胜 / 1 负 / 两笔混合）；
- 做空方向与亏损；分数仓位（0.5 → 收益减半）；
- 最大回撤（涨后深跌 → 50%）。

运行：`build\tests\build_backtest.bat` → 全部断言 PASS。

## 10. 已知简化与扩展路线

- **单标的**：组合层（多腿权重聚合净值、行业/个股对冲）后续加 `RunPortfolio(legs, weights)`。
- **成交量/流动性**：当前不限制单bar可成交量；可扩展 `max_participation`（占该 bar 成交额比例上限）与滑点 `slippage`。
- **分红/送转/停牌**：当前按价格序列直接回测；复权应在输入前完成（`AdjustFactorStore`），停牌 bar 缺失由输入序列决定。
- **年化口径**：分钟线按 bar 数外推，若需真实交易日年化，引入 `annualization_bars` 配置。
- **UI/CLI**：`kline.exe` 已链入引擎；后续可加 `--backtest <信号文件>` 直接跑真实数据出净值/绩效。
