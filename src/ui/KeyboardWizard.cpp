#include "KeyboardWizard.h"
#include "IndicatorManager.h"
#include "SymbolIndex.h"
#include "FormulaManager.h"
#include "chan/chan_manager.h"
#include "features/BacktestController.h"   // 换股后自动重跑回测
#include "platform/IWindow.h"
#include "platform/fs_util.h"
#include <cwctype>

namespace keyboard_wizard {

namespace {

using PaletteEntry = AppState::PaletteEntry;

// 合并候选：先标的（代码/拼音/中文名命中），后指标。
// 与通达信一致：敲字母时两类都参与匹配，用户上下选择。
void Rebuild(AppState& state) {
    state.palette_matches.clear();

    // 命令词（CMF / CHAN）先给一条候选：否则输入完整命令时列表为空、面板显示
    // 「（无匹配指标/标的/公式）」，用户会以为没生效。kind = 3 表示命令开关。
    {
        struct CmdWord { const wchar_t* text; const wchar_t* name; int id; };
        static const CmdWord kCmds[] = {
            { L"CMF",  L"筹码分布", 0 },
            { L"CHAN", L"缠论标注", 1 },
        };
        for (const CmdWord& c : kCmds) {
            if (state.palette_text != c.text) continue;
            PaletteEntry item;
            item.kind   = 3;
            item.index  = c.id;
            item.name   = c.name;
            item.abbrev = c.text;
            state.palette_matches.push_back(std::move(item));
            break;
        }
    }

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

    // 用户公式（DSL）：键盘精灵也能按名字调出用户写的指标
    const std::vector<int> uformulas = formula_manager::SearchFormulas(state.palette_text);
    for (int i : uformulas) {
        PaletteEntry item;
        item.kind    = 2;
        item.index   = i;
        item.name    = formula_manager::FormulaDisplayName(i);
        item.uf_main = formula_manager::FormulaIsMain(i);
        state.palette_matches.push_back(std::move(item));
    }

    if (state.palette_sel < 0) state.palette_sel = 0;
    if (state.palette_sel >= (int)state.palette_matches.size())
        state.palette_sel = (int)state.palette_matches.size() - 1;

    // 输入正好等于某个指标代码时，把它提到第一位。
    // 否则 HSL / VOL 这类短代码同时也是大量股票的拼音缩写（HSL：黄山旅游 HSLY、
    // 哈三联 HSL…），敲完回车反而选中一只股票，指标沉在列表末尾。
    const int exact_indicator = indicator_catalog::FindByCode(state.palette_text);
    if (exact_indicator >= 0) {
        for (size_t i = 0; i < state.palette_matches.size(); ++i) {
            const PaletteEntry& item = state.palette_matches[i];
            if (item.kind != 0 || item.index != exact_indicator) continue;
            if (i != 0) {
                PaletteEntry lifted = item;
                state.palette_matches.erase(state.palette_matches.begin() + (long)i);
                state.palette_matches.insert(state.palette_matches.begin(), std::move(lifted));
            }
            state.palette_sel = 0;
            break;
        }
    }

    // 用户公式精确命中同样提到第一位
    const int exact_uf = formula_manager::FindFormulaByName(state.palette_text);
    if (exact_uf >= 0) {
        for (size_t i = 0; i < state.palette_matches.size(); ++i) {
            const PaletteEntry& item = state.palette_matches[i];
            if (item.kind != 2 || item.index != exact_uf) continue;
            if (i != 0) {
                PaletteEntry lifted = item;
                state.palette_matches.erase(state.palette_matches.begin() + (long)i);
                state.palette_matches.insert(state.palette_matches.begin(), std::move(lifted));
            }
            state.palette_sel = 0;
            break;
        }
    }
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
    // 命令式开关：输入 CMF 回车 -> 切换筹码分布（主图附加层，非 catalog 指标）
    // （原快捷键是 CYQ，按用户要求改为 CMF）
    if (state.palette_text == L"CMF") {
        state.cost.enabled = !state.cost.enabled;
        indicator_manager::RebuildCost(state);
        // 筹码开关改变绘图区右界：保持可见根数 + 最新一根贴右边缘，重排 K 线向左压缩；
        // 否则 K 线仍按旧（宽）绘图区排布，最右若干根溢出到筹码面板区被盖住。
        indicator_manager::ReflowKeepRightAnchor(state);
        state.palette_active = false;
        if (state.hwnd) plat::InvalidateWindow(state.hwnd);
        return;
    }
    // 命令式开关：输入 CHAN 回车 -> 切换缠论主图标注（笔/线段/中枢/买卖点）
    if (state.palette_text == L"CHAN") {
        chan_manager::ToggleChan(state);
        state.palette_active = false;
        if (state.hwnd) plat::InvalidateWindow(state.hwnd);
        return;
    }
    if (!state.palette_matches.empty() && state.palette_sel >= 0 &&
        state.palette_sel < (int)state.palette_matches.size()) {
        const PaletteEntry& picked = state.palette_matches[(size_t)state.palette_sel];
        if (picked.kind == 1) {
            std::string code = plat::WideToUtf8(picked.symbol);
            indicator_manager::SwitchSymbol(state, code);
            // 用户启用过回测 → 对新标的用同样参数自动重跑并刷新绩效/副图
            backtest_controller::OnSymbolChanged(state);
        } else if (picked.kind == 2) {
            formula_manager::ApplyUserFormulaByIndex(&state, picked.index);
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
    } else if (ch == L'\b' || ch == 0x7F) {   // 0x08=Windows 退格；0x7F=macOS 退格(DEL)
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
