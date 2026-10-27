// 回归：1) 追加均线默认值 = 前一条 ×2；2) 点开输入框即清空，键入不拼接旧值
// 编译：cmd /c C:\new_tdx64_reversed\_tools\build_vp.bat
#include <cstdio>
#include <cwctype>
#include <string>

#include "AppState.h"
#include "IndicatorCatalog.h"
#include "IndicatorManager.h"
#include "Painter.h"

// 模拟点击输入框进入编辑态（与 InputController::BeginParamEdit 等价：点开即清空）
static void BeginEdit(AppState& state, int catalog, int row, int param_index, int item_index, int kind) {
    const indicator_catalog::ParamSlot& slot =
        state.indicator_params[(size_t)catalog].slots[(size_t)param_index];
    state.param_edit_catalog = catalog;
    state.param_edit_row = row;
    state.param_edit_text.clear();
    state.param_edit_any = false;
    state.param_edit_digit = false;
    if (kind == (int)indicator_catalog::ParamType::PeriodList) {
        state.param_edit_prev_item = slot.list[(size_t)item_index];
    } else {
        state.param_edit_prev_num = slot.num;
    }
}

// 模拟键入一个字符（与 WM_CHAR -> ApplyParamEditText 等价）
static void TypeChar(AppState& state, int catalog, wchar_t ch) {
    if (ch == L'\b') {
        if (!state.param_edit_text.empty()) {
            state.param_edit_any = true;
            state.param_edit_text.pop_back();
        }
    } else {
        if (!state.param_edit_any) state.param_edit_text.clear();
        state.param_edit_any = true;
        if (std::iswdigit((wint_t)ch)) state.param_edit_digit = true;
        state.param_edit_text.push_back(ch);
    }
    if (state.param_edit_row < 0 || state.param_edit_text.empty()) return;
    const AppState::ParamRowBinding& b = state.param_row_bindings[(size_t)state.param_edit_row];
    indicator_manager::SetSlotFromText(state, catalog, b.param_index, b.item_index,
                                       state.param_edit_text);
}

static int FindRow(const AppState& state, int param_index) {
    for (size_t i = 0; i < state.param_row_bindings.size(); ++i)
        if (state.param_row_bindings[i].param_index == param_index) return (int)i;
    return -1;
}

int main() {
    AppState& state = AppState::Get();
    state.client_w = 1280;
    state.client_h = 720;
    indicator_manager::EnsureParams(state);

    const int oe = indicator_catalog::FindByCode(L"ONE_EURO");
    indicator_manager::ActivateIndicator(state, oe);
    state.param_panel_catalog = oe;
    painter::ComputeParamPanel(state);
    indicator_manager::SetSlotFromText(state, oe, 1, 0, L"0.07");

    // 场景 1：点开 beta（清空）后直接点"添加均线" -> beta 保持 0.07
    int row = FindRow(state, 1);
    BeginEdit(state, oe, row, 1, 0, (int)indicator_catalog::ParamType::Float);
    const size_t p0 = state.indicator_params[(size_t)oe].slots[0].list.size();
    const int last_before = state.indicator_params[(size_t)oe].slots[0].list.back();
    indicator_manager::AddListItem(state, oe, 0);
    const indicator_catalog::ParamSet& set1 = state.indicator_params[(size_t)oe];
    const bool ok1 = (set1.slots[1].num == 0.07f) && (set1.slots[0].list.size() == p0 + 1);
    printf("[场景1] 点开即清空+添加均线: beta=%.4f (期望 0.07)  %s\n",
           (double)set1.slots[1].num, ok1 ? "PASS" : "FAIL");

    // 场景 2：追加默认值 = 前一条 ×2
    const int new_period = set1.slots[0].list.back();
    const bool ok2 = (new_period == last_before * 2);
    printf("[场景2] 追加周期默认值: %d -> %d (期望 %d)  %s\n", last_before, new_period,
           last_before * 2, ok2 ? "PASS" : "FAIL");

    // 场景 3：周期默认 50，点开输入框键入 100 -> 必须得到 100，而不是 50100
    indicator_manager::SetSlotFromText(state, oe, 0, 0, L"50");   // 周期1 = 50
    painter::ComputeParamPanel(state);
    int prow = -1;
    for (size_t i = 0; i < state.param_row_bindings.size(); ++i)
        if (state.param_row_bindings[i].param_index == 0 && state.param_row_bindings[i].item_index == 0)
            prow = (int)i;
    printf("[场景3] 编辑前 周期1=%d\n", state.indicator_params[(size_t)oe].slots[0].list[0]);
    BeginEdit(state, oe, prow, 0, 0, (int)indicator_catalog::ParamType::PeriodList);
    printf("[场景3] 点开后编辑框文本=\"%ls\" (长度 %zu)\n", state.param_edit_text.c_str(),
           state.param_edit_text.size());
    for (wchar_t ch : std::wstring(L"100")) TypeChar(state, oe, ch);
    const int edited = state.indicator_params[(size_t)oe].slots[0].list[0];
    const bool ok3 = (edited == 100);
    printf("[场景3] 键入 100 后 周期1=%d  %s\n", edited, ok3 ? "PASS" : "FAIL");

    // 场景 4：周期列表项也点开即清空（编辑第 1 个周期为 7）
    painter::ComputeParamPanel(state);
    prow = -1;
    for (size_t i = 0; i < state.param_row_bindings.size(); ++i)
        if (state.param_row_bindings[i].param_index == 0 && state.param_row_bindings[i].item_index == 0)
            prow = (int)i;
    BeginEdit(state, oe, prow, 0, 0, (int)indicator_catalog::ParamType::PeriodList);
    for (wchar_t ch : std::wstring(L"7")) TypeChar(state, oe, ch);
    const int first_period = state.indicator_params[(size_t)oe].slots[0].list[0];
    const bool ok4 = (first_period == 7);
    printf("[场景4] 周期1 输入 7 -> %d  %s\n", first_period, ok4 ? "PASS" : "FAIL");

    return (ok1 && ok2 && ok3 && ok4) ? 0 : 1;
}
