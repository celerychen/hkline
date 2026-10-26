#include "KeyboardWizard.h"
#include "IndicatorManager.h"
#include <cwctype>

namespace keyboard_wizard {

void PaletteOpen(AppState& state) {
    state.palette_active = true;
    state.palette_text.clear();
    state.palette_matches = indicator_catalog::Search(L"");
    state.palette_sel = 0;
}

void PaletteRefresh(AppState& state) {
    state.palette_matches = indicator_catalog::Search(state.palette_text);
    if (state.palette_matches.empty()) {
        state.palette_sel = 0;
        return;
    }
    if (state.palette_sel < 0) state.palette_sel = 0;
    if (state.palette_sel >= (int)state.palette_matches.size())
        state.palette_sel = (int)state.palette_matches.size() - 1;
}

void PaletteConfirm(AppState& state) {
    if (!state.palette_matches.empty() && state.palette_sel >= 0 &&
        state.palette_sel < (int)state.palette_matches.size()) {
        indicator_manager::ActivateIndicator(state, state.palette_matches[(size_t)state.palette_sel]);
    }
    state.palette_active = false;
}

void HandleCommandChar(AppState& state, wchar_t ch) {
    if (!state.palette_active) {
        if (std::iswalnum((wint_t)ch)) {          // 敲字母/数字即唤起键盘精灵
            PaletteOpen(state);
            state.palette_text.push_back((wchar_t)std::towupper(ch));
            PaletteRefresh(state);
        }
        return;
    }

    if (ch == L'\r') {
        PaletteConfirm(state);
    } else if (ch == L'\b') {
        if (!state.palette_text.empty()) state.palette_text.pop_back();
        PaletteRefresh(state);
    } else if (ch == 0x1B) {
        state.palette_active = false;
    } else if (std::iswalnum((wint_t)ch)) {
        state.palette_text.push_back((wchar_t)std::towupper(ch));
        PaletteRefresh(state);
    }
}

} // namespace keyboard_wizard
