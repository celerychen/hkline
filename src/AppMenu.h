#pragma once
// ============================================================
// AppMenu：主菜单栏（数据 / 指标 / AI模型）
//   指标子菜单按目录动态生成，勾选状态由 IndicatorManager 同步
//   （反映当前实际显示的指标；再点一次即取消显示）
// ============================================================
#include <windows.h>
#include "AppState.h"

namespace app_menu {

// 创建菜单并挂到窗口；返回主菜单句柄
HMENU Build(AppState& state, HINSTANCE hInst, HWND hwnd);

// 在指标上右键：弹出"修改指标参数 / 删除指标"上下文菜单（顶部显示当前指标及参数）
bool ShowIndicatorContextMenu(AppState& state, HWND hwnd, int catalog, int x, int y);

} // namespace app_menu
