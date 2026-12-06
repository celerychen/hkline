#pragma once
// ============================================================
// InputController：窗口消息分发
//   WndProc 仅做 C 回调转发，所有逻辑在此处理。
//   内部通过 AppState::Get() 访问全局封装状态。
// ============================================================
#include "platform/IWindow.h"
#ifdef _WIN32
#include <windows.h>
#endif

class AppState;          // 前向声明即可（避免把 AppState.h 拖进所有调用方）

namespace input_controller {

#ifdef _WIN32
// 对应原 WndProc 的全部消息处理（WM_SIZE / 键盘 / 鼠标 / 菜单 / 绘制…）
LRESULT HandleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
#endif

// 平台无关事件入口。Windows 迁移期复用 HandleMessage；Mac 后端直接处理归一化事件。
intptr_t HandleEvent(const plat::Event& e);

// 菜单命令入口（Mac NSMenu 使用；Windows 走 WM_COMMAND）。
void HandleMenuCommand(int id);

// 缩放且保持光标停在同一根 K 线（通达信行为）。factor > 1 放大。
// 供自动化验证（main.cpp --zoom）与 wheel / ↑↓ 共用同一条路径。
void ZoomKeepingCursor(AppState& state, float factor);

} // namespace input_controller
