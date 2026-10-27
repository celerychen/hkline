#pragma once
// ============================================================
// KeyboardWizard：通达信式键盘精灵
//   敲字母 -> 弹出匹配指标列表 -> 回车确认 -> 激活指标
// 所有函数以 AppState& 为第一参数。
// ============================================================
#include "AppState.h"

namespace keyboard_wizard {

void PaletteOpen(AppState& state);
void PaletteRefresh(AppState& state);
void PaletteConfirm(AppState& state);
void PaletteClose(AppState& state);      // Esc 关闭（清空输入与候选）

// 键盘输入的唯一样板：WM_CHAR 和 --keys（自动化验证）都走这里
void HandleCommandChar(AppState& state, wchar_t ch);

} // namespace keyboard_wizard
