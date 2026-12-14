#pragma once
// ============================================================
// features/BacktestController.h —— 回测编排层
// ------------------------------------------------------------
// 唯一负责「跑回测 + 写 AppState + 刷新视图 + 触发重绘」的入口。
// 菜单、键盘精灵换股、命令行统一走这里，避免各处重复执行逻辑/清理逻辑。
// 数据计算委托 backtest_view::Build；面板显示委托 ui::perf_panel。
// ============================================================
#include "AppState.h"
#include "backtest/BacktestView.h"

namespace backtest_controller {

// 是否允许对当前状态跑回测：股票 + 复权 + 有数据。
bool CanRun(const AppState& state);

// 用给定参数跑回测；成功则持久化 config 到 state 并刷新面板/重绘。
// 失败（非法状态/无区间）返回 false，不改动视图。
bool Run(AppState& state, const backtest_view::Config& cfg);

// 键盘精灵换股后调用：若用户此前启用过回测（config.enabled 标记），
// 用持久化的参数对新标的自动重跑；否则仅清理旧视图。
void OnSymbolChanged(AppState& state);

// 显式清理回测视图与面板（切不复权/指数等）。
void Clear(AppState& state);

} // namespace backtest_controller
