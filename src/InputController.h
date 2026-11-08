#pragma once
// ============================================================
// InputController：窗口消息分发
//   WndProc 仅做 C 回调转发，所有逻辑在此处理。
//   内部通过 AppState::Get() 访问全局封装状态。
// ============================================================
#include <windows.h>
#include "platform/IWindow.h"

class AppState;          // 前向声明即可（避免把 AppState.h 拖进所有调用方）

namespace input_controller {

// 对应原 WndProc 的全部消息处理（WM_SIZE / 键盘 / 鼠标 / 菜单 / 绘制…）
LRESULT HandleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

// 平台无关事件入口（P2）。迁移期：内部复用 HandleMessage（取 Event 里的原始消息）。
intptr_t HandleEvent(const plat::Event& e);

// 缩放且保持光标停在同一根 K 线（通达信行为）。factor > 1 放大。
// 供自动化验证（main.cpp --zoom）与 wheel / ↑↓ 共用同一条路径。
void ZoomKeepingCursor(AppState& state, float factor);

} // namespace input_controller
