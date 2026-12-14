#pragma once
// ============================================================
// render/BacktestPanes.h —— 回测副图（净值 / 回撤）绘制模块
// ------------------------------------------------------------
// 职责单一：把 AppState::backtest_view 的 nav / drawdown 两条全量对齐序列
// 画到两个独立副图上，与 K 线逐根同步。区间外是 NaN，天然断点留空。
// 不参与回测计算（数据由 backtest_view 产出），不碰绩效面板（ui::perf_panel）。
// ============================================================
#include "AppState.h"
#include "DrawCommand.h"
#include <vector>

namespace backtest_panes {

// 当前状态需要额外几个副图槽：启用回测=2（净值、回撤），否则=0。
int ExtraPaneCount(const AppState& state);

// 由 LayoutPanes 在分配完 sub_rects 后调用，登记回测两槽的下标。
void AssignSlots(AppState& state);

// 把回测两槽的 PaneMapping 量程写入 state.pane_maps（在 Painter 建映射阶段调用）。
void FillMappings(AppState& state, int first_visible, int last_visible);

// 绘制净值/回撤两格（网格 + Y 轴刻度 + 折线 + 标题），追加到 commands。
void Draw(AppState& state, const KLineSeries& bars,
          std::vector<drawcmd::DrawCommand>& commands,
          std::deque<std::wstring>& text_pool,
          float plot_right, float bar_width);

} // namespace backtest_panes
