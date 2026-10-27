// 回归：退格清空 beta 后点"添加均线"，beta 必须保持编辑前的值（不能被清零）
// 编译：cmd /c C:\new_tdx64_reversed\_tools\build_vp.bat
#include <cstdio>
#include <cwctype>
#include <string>

#include "AppState.h"
#include "IndicatorCatalog.h"
#include "IndicatorManager.h"
#include "Painter.h"

// 模拟点击输入框进入编辑态（与 InputController::BeginParamEdit 等价）
static void BeginEdit(AppState& state, int catalog, int row, int param_index, int item_index, int kind) {
    const indicator_catalog::ParamSlot& slot = state.indicator_params[(size_t)catalog].slots[(size_t)param_index];
    state.param_edit_catalog = catalog;
    state.param_edit_row = row;
    if (kind == (int)indicator_catalog::ParamType::PeriodList) {
        state.param_edit_text = std::to_wstring(slot.list[(size_t)item_index]);
        state.param_edit_prev_item = slot.list[(size_t)item_index];
    } else {
        wchar_t buf[32];
        if (slot.num - (float)(int)slot.num == 0.f) swprintf_s(buf, L"%d", (int)slot.num);
        else                                        swprintf_s(buf, L"%.2f", slot.num);
        state.param_edit_text = buf;
        state.param_edit_prev_num = slot.num;
    }
}

// 模拟键入一个字符：立即应用（与 WM_CHAR -> ApplyParamEditText 等价）
static void TypeChar(AppState& state, int catalog, wchar_t ch) {
    if (ch == L'\b') {
        if (!state.param_edit_text.empty()) {
            state.param_edit_any = true;
            state.param_edit_text.pop_back();
        }
    } else {
        if (!state.param_edit_any) state.param_edit_text.clear();   // 首次键入等同全选替换
        state.param_edit_any = true;
        if (std::iswdigit((wint_t)ch)) state.param_edit_digit = true;
        state.param_edit_text.push_back(ch);
    }
    if (state.param_edit_row < 0 || state.param_edit_text.empty()) return;
    const AppState::ParamRowBinding& b = state.param_row_bindings[(size_t)state.param_edit_row];
    indicator_manager::SetSlotFromText(state, catalog, b.param_index, b.item_index, state.param_edit_text);
}

static float Beta(AppState& state, int catalog, int beta_slot) {
    return state.indicator_params[(size_t)catalog].slots[(size_t)beta_slot].num;
}

int main() {
    AppState& state = AppState::Get();
    state.client_w = 1280;
    state.client_h = 720;
    indicator_manager::EnsureParams(state);

    const int oe = indicator_catalog::FindByCode(L"ONE_EURO");
    indicator_manager::ActivateIndicator(state, oe);            // 参数面板聚焦 ONE_EURO
    state.param_panel_catalog = oe;
    painter::ComputeParamPanel(state);                          // 建立行绑定

    // 先把 beta 改成 0.07（模拟用户之前的选择）
    indicator_manager::SetSlotFromText(state, oe, 1, 0, L"0.07");
    printf("[setup] beta=%.4f rows=%zu\n", (double)Beta(state, oe, 1), state.param_row_bindings.size());

    // 找到 beta 所在行
    int beta_row = -1;
    for (size_t i = 0; i < state.param_row_bindings.size(); ++i)
        if (state.param_row_bindings[i].param_index == 1) beta_row = (int)i;
    printf("[setup] beta_row=%d\n", beta_row);

    // 场景 1：点进 beta 框 -> 退格清空（到 "0.0"）-> 点"添加均线"
    BeginEdit(state, oe, beta_row, 1, 0, (int)indicator_catalog::ParamType::Float);
    printf("[edit ] text=%ls beta=%.4f\n", state.param_edit_text.c_str(), (double)Beta(state, oe, 1));
    TypeChar(state, oe, L'\b');    // "0.0"
    printf("[edit ] text=%ls beta=%.4f\n", state.param_edit_text.c_str(), (double)Beta(state, oe, 1));
    TypeChar(state, oe, L'\b');    // "0."
    printf("[edit ] text=%ls beta=%.4f\n", state.param_edit_text.c_str(), (double)Beta(state, oe, 1));
    TypeChar(state, oe, L'\b');    // "0"
    printf("[edit ] text=%ls beta=%.4f\n", state.param_edit_text.c_str(), (double)Beta(state, oe, 1));

    const size_t before_periods = state.indicator_params[(size_t)oe].slots[0].list.size();
    indicator_manager::AddListItem(state, oe, 0);                // 点"添加均线"
    const size_t after_periods = state.indicator_params[(size_t)oe].slots[0].list.size();
    printf("[append] periods %zu -> %zu, beta=%.4f\n", before_periods, after_periods,
           (double)Beta(state, oe, 1));
    const bool ok1 = (after_periods == before_periods + 1) && (Beta(state, oe, 1) == 0.07f);
    printf("%s\n", ok1 ? "[PASS] 场景1 添加均线后 beta 保持 0.07" : "[FAIL] 场景1 beta 被改动");

    // 场景 2：正常输入完整值后点"添加均线" -> 保留新值
    painter::ComputeParamPanel(state);
    beta_row = -1;
    for (size_t i = 0; i < state.param_row_bindings.size(); ++i)
        if (state.param_row_bindings[i].param_index == 1) beta_row = (int)i;
    BeginEdit(state, oe, beta_row, 1, 0, (int)indicator_catalog::ParamType::Float);
    for (wchar_t ch : std::wstring(L"\b\b\b\b")) TypeChar(state, oe, ch);   // 清空
    for (wchar_t ch : std::wstring(L"0.12"))     TypeChar(state, oe, ch);   // 输入新值
    printf("[edit ] text=%ls beta=%.4f\n", state.param_edit_text.c_str(), (double)Beta(state, oe, 1));
    indicator_manager::AddListItem(state, oe, 0);
    printf("[append] beta=%.4f\n", (double)Beta(state, oe, 1));
    const bool ok2 = (Beta(state, oe, 1) == 0.12f);
    printf("%s\n", ok2 ? "[PASS] 场景2 完整输入后添加均线保留新值 0.12" : "[FAIL] 场景2");

    // 场景 3：点开输入框后直接键入（不先退格）-> 应替换旧值而不是拼接
    painter::ComputeParamPanel(state);
    beta_row = -1;
    for (size_t i = 0; i < state.param_row_bindings.size(); ++i)
        if (state.param_row_bindings[i].param_index == 1) beta_row = (int)i;
    BeginEdit(state, oe, beta_row, 1, 0, (int)indicator_catalog::ParamType::Float);
    for (wchar_t ch : std::wstring(L"0.15")) TypeChar(state, oe, ch);
    printf("[edit ] text=%ls beta=%.4f\n", state.param_edit_text.c_str(), (double)Beta(state, oe, 1));
    const bool ok3 = (Beta(state, oe, 1) == 0.15f);
    printf("%s\n", ok3 ? "[PASS] 场景3 直接键入替换旧值 0.15" : "[FAIL] 场景3 新值被拼接到旧值后面");

    return (ok1 && ok2 && ok3) ? 0 : 1;
}
