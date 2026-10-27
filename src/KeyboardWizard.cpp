#include "KeyboardWizard.h"
#include "IndicatorManager.h"
#include "SymbolIndex.h"
#include <cwctype>

namespace keyboard_wizard {

namespace {

using PaletteEntry = AppState::PaletteEntry;

// 合并候选：先标的（代码/拼音/中文名命中），后指标。
// 与通达信一致：敲字母时两类都参与匹配，用户上下选择。
void Rebuild(AppState& state) {
    state.palette_matches.clear();

    const std::vector<int> symbols = symbol_index::Search(state.palette_text, 40);
    for (int index : symbols) {
        const symbol_index::SymbolEntry& entry = symbol_index::Entries()[(size_t)index];
        PaletteEntry item;
        item.kind   = 1;
        item.index  = index;
        item.symbol.assign(entry.code.begin(), entry.code.end());
        item.name   = entry.name;
        item.abbrev = entry.abbrev;
        state.palette_matches.push_back(std::move(item));
    }

    const std::vector<int> indicators = indicator_catalog::Search(state.palette_text);
    for (int catalog : indicators) {
        PaletteEntry item;
        item.kind  = 0;
        item.index = catalog;
        state.palette_matches.push_back(std::move(item));
    }

    if (state.palette_sel < 0) state.palette_sel = 0;
    if (state.palette_sel >= (int)state.palette_matches.size())
        state.palette_sel = (int)state.palette_matches.size() - 1;
}

} // namespace

void PaletteOpen(AppState& state) {
    state.palette_active = true;
    state.palette_text.clear();
    state.palette_sel = 0;
    Rebuild(state);
}

void PaletteRefresh(AppState& state) {
    Rebuild(state);
}

void PaletteConfirm(AppState& state) {
    if (!state.palette_matches.empty() && state.palette_sel >= 0 &&
        state.palette_sel < (int)state.palette_matches.size()) {
        const PaletteEntry& picked = state.palette_matches[(size_t)state.palette_sel];
        if (picked.kind == 1) {
            std::string code(picked.symbol.begin(), picked.symbol.end());
            indicator_manager::SwitchSymbol(state, code);
        } else {
            indicator_manager::ActivateIndicator(state, picked.index);
        }
    }
    state.palette_active = false;
}

void PaletteClose(AppState& state) {
    state.palette_active = false;
    state.palette_text.clear();
    state.palette_matches.clear();
    state.palette_sel = 0;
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
        PaletteClose(state);
    } else if (std::iswalnum((wint_t)ch)) {
        state.palette_text.push_back((wchar_t)std::towupper(ch));
        PaletteRefresh(state);
    }
}

} // namespace keyboard_wizard
