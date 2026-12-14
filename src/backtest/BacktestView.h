#pragma once
// ============================================================
// backtest/BacktestView.h —— 回测「表现层数据」模块（纯数据 + 纯计算，无 UI 依赖）
// ------------------------------------------------------------
// 职责单一：
//   * Config  : 用户在菜单里设定的回测参数（持久化，供换股自动重跑复用）
//   * ViewData: 与全量 K 线「索引对齐」的净值 / 回撤序列 + 绩效汇总 + 买卖点
//   * Build() : 纯函数——输入 bars + 参数，产出 ViewData；不碰 AppState、不碰绘制。
//
// 对齐约定（关键）：nav / drawdown 长度 == 全量 bars.size()，回测区间外填 NaN。
//   绘制层按 NaN 断点天然留空，因此曲线与 K 线逐根同步，缩放/平移无需额外逻辑。
// ============================================================
#include "backtest.h"
#include "KLineData.h"
#include <string>
#include <vector>

namespace backtest_view {

// 用户回测参数（菜单输入后持久化为 AppState::backtest_config）
struct Config {
    bool  follow = false;         // 用户主动跑过一次回测后常驻：换股自动重跑
    long long start = 0;          // 回测起始日期 YYYYMMDD；<=0 表示全量首根
    long long end   = 0;          // 回测结束日期 YYYYMMDD；<=0 表示全量末根
    double gain_pct       = 3.4;  // 倍量当日最小涨幅（%）
    double volume_ratio   = 1.4;  // 成交量倍量下限
    double take_profit_pct= 3.0;  // 两日止盈（%）
};

// 一次回测的可视化结果（AppState::backtest_view 持有）
struct ViewData {
    bool        enabled = false;       // 是否处于「已回测并可展示」状态
    std::string symbol;                // 结果归属标的（失效判据之一）
    int         adjust_mode = -1;      // 结果归属复权模式（失效判据之一）
    size_t      bar_count = 0;         // 结果归属的 bars 长度（失效判据之一）
    int         first = -1, last = -1; // 回测区间在 bars 中的索引（含端点）
    long long   first_time = 0, last_time = 0; // 回测区间真实起止日期（面板展示用）
    std::vector<float> nav;            // 全量对齐净值；区间外 NaN
    std::vector<float> drawdown;       // 全量对齐回撤（正数 0~1）；区间外 NaN
    backtest::Performance perf;        // 绩效汇总（面板七项指标来源）
    std::vector<backtest::Trade> trades; // 买卖点，索引已偏移到全量 bars
};

// 纯计算：跑一次倍量回测并把结果对齐到全量 bars。
// 不复权 / 非股票 / 空数据 / 参数非法 / 区间无 K 线 → 返回 enabled=false 的空结果。
ViewData Build(const KLineSeries& bars, const std::string& symbol,
               const std::string& name, int adjust_mode,
               bool is_index, const Config& cfg);

// 将日期区间定位到 bars 索引；未命中返回 first>last。0 日期视为全量端点。
void ResolveRange(const KLineSeries& bars, long long start, long long end,
                  int& first, int& last);

// 把一个已有的 BacktestResult 包装成全量对齐的 ViewData（供 headless 诊断路径复用，
// 与 Build 共享同一套对齐口径，避免两处重复实现）。
ViewData FromResult(const KLineSeries& bars, const std::string& symbol,
                    int adjust_mode, int first, int last,
                    const backtest::BacktestResult& rr);

} // namespace backtest_view
