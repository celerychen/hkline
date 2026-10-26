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

} // namespace app_menu
