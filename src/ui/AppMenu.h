#pragma once
// ============================================================
// AppMenu：主菜单栏（数据 / 指标 / AI模型）
//   指标子菜单按目录动态生成，勾选状态由 IndicatorManager 同步
//   （反映当前实际显示的指标；再点一次即取消显示）
// ============================================================
#include "AppState.h"

namespace app_menu {

// 创建菜单并挂到窗口；返回主菜单句柄
plat::MenuHandle Build(AppState& state, plat::InstanceHandle hInst, plat::WindowHandle hwnd);

// 在指标上右键：弹出"修改指标参数 / 删除指标"上下文菜单（顶部显示当前指标及参数）
bool ShowIndicatorContextMenu(AppState& state, plat::WindowHandle hwnd, int catalog, int x, int y);

// 指标显示状态变化后刷新勾选/已显示指标(N)。Windows 只改 HMENU；macOS 重建 NSMenu。
void Refresh(AppState& state);

// 策略回测→倍量→倍量模式：对当前股票指定区间跑倍量模式，
// 通过编排层写入 state.backtest_view（买卖点 + 绩效 + 净值/回撤）。
bool RunBacktestVolume(AppState& state, long long start_date, long long end_date,
                       double gain_pct, double volume_ratio, double take_profit_pct);

// Mac：弹出参数面板（区间/涨幅/量比/止盈）后调用 RunBacktestVolume。
bool RunBacktestVolumeDialog(AppState& state);

} // namespace app_menu
