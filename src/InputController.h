#pragma once
// ============================================================
// InputController：窗口消息分发
//   WndProc 仅做 C 回调转发，所有逻辑在此处理。
//   内部通过 AppState::Get() 访问全局封装状态。
// ============================================================
#include <windows.h>

namespace input_controller {

// 对应原 WndProc 的全部消息处理（WM_SIZE / 键盘 / 鼠标 / 菜单 / 绘制…）
LRESULT HandleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

} // namespace input_controller
