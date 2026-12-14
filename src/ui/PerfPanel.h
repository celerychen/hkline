#pragma once
// ============================================================
// ui/PerfPanel.h —— 绩效指标浮动面板（跨平台抽象）
// ------------------------------------------------------------
// 非模态小窗，展示绩效汇总（区间/交易次数/胜率/终值/最大回撤/夏普/卡玛）。
// 数据只读 AppState::backtest_view，不参与回测计算。
// 平台实现：ui/mac/PerfPanelMac.mm、ui/win/PerfPanelWin.cpp。
// ============================================================
#include "AppState.h"

namespace ui::perf_panel {

// 显示或刷新面板（已显示则原地更新，未显示则创建并置于主窗前方）。
// 数据来自 state.backtest_view；view.enabled=false 时内部直接 Hide。
void ShowOrUpdate(const AppState& state);

// 关闭面板（清数据、释放窗口）。
void Hide();

} // namespace ui::perf_panel
