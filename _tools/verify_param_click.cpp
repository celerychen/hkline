// 用真实消息链路复现：点"添加均线"按钮后 ONE_EURO 的 beta 是否被置零
// 编译：cmd /c C:\new_tdx64_reversed\_tools\build_vp.bat
#include <cstdio>
#include <cwctype>
#include <string>

#include <windows.h>
#include <windowsx.h>

#include "AppState.h"
#include "IndicatorCatalog.h"
#include "IndicatorManager.h"
#include "InputController.h"
#include "LocalDataLoader.h"
#include "Painter.h"

static LRESULT CALLBACK TestWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    return input_controller::HandleMessage(hwnd, msg, wp, lp);
}

static HWND MakeWindow() {
    WNDCLASSA wc{};
    wc.lpfnWndProc = TestWndProc;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.lpszClassName = "ParamEditTestWnd";
    RegisterClassA(&wc);
    return CreateWindowExA(0, wc.lpszClassName, "t", WS_OVERLAPPEDWINDOW,
                           0, 0, 1280, 720, nullptr, nullptr, wc.hInstance, nullptr);
}

static void Click(HWND hwnd, float cx, float cy) {
    const LPARAM lp = MAKELPARAM((int)cx, (int)cy);
    SendMessage(hwnd, WM_LBUTTONDOWN, MK_LBUTTON, lp);
    SendMessage(hwnd, WM_LBUTTONUP, 0, lp);
}

static void TypeChar(HWND hwnd, wchar_t ch) {
    SendMessage(hwnd, WM_CHAR, (WPARAM)ch, 0);
}

static float Beta(AppState& state, int catalog) {
    return state.indicator_params[(size_t)catalog].slots[1].num;
}

int main() {
    AppState& state = AppState::Get();
    HWND hwnd = MakeWindow();
    state.hwnd = hwnd;
    state.client_w = 1280;
    state.client_h = 720;
    indicator_manager::EnsureParams(state);

    // 必须有行情数据，否则 RebuildIndicator 会早退，真实重建路径跑不到
    {
        std::string csv = AppState::GetExeDir() + "\\data\\sh000001_daily.csv";
        KLineSeries bars;
        if (LoadBaostockCsv(csv, bars) && !bars.empty()) state.PublishMarketData(std::move(bars));
        else indicator_manager::GenerateFakeData(state, 500);
    }

    const int oe = indicator_catalog::FindByCode(L"ONE_EURO");
    indicator_manager::ActivateIndicator(state, oe);
    indicator_manager::PrepareView(state);
    indicator_manager::SetSlotFromText(state, oe, 1, 0, L"0.07");   // 用户先选好 beta
    state.param_panel_catalog = oe;

    ParamPanelLayout L = painter::ComputeParamPanel(state);
    printf("[setup] beta=%.4f rows=%zu panel=(%.0f,%.0f)-(%.0f,%.0f)\n",
           (double)Beta(state, oe), L.rows.size(), L.x0, L.y0, L.x1, L.y1);

    // --- 流程 A：直接点"添加均线"（x 按钮区最右侧那个 +）---
    int add_row = -1;
    for (size_t i = 0; i < L.rows.size(); ++i)
        if (L.rows[i].has_add) add_row = (int)i;
    if (add_row < 0) { printf("[FAIL] 没找到追加按钮\n"); return 1; }
    const ParamRowRects& ar = L.rows[(size_t)add_row];
    printf("[A] 点击追加按钮 @ (%.0f, %.0f) y=%.0f..%.0f\n",
           (ar.add_x0 + ar.add_x1) * 0.5f, (ar.add_y0 + ar.add_y1) * 0.5f, ar.add_y0, ar.add_y1);
    Click(hwnd, (ar.add_x0 + ar.add_x1) * 0.5f, (ar.add_y0 + ar.add_y1) * 0.5f);
    printf("[A] 点完 beta=%.4f periods=%zu  %s\n", (double)Beta(state, oe),
           state.indicator_params[(size_t)oe].slots[0].list.size(),
           Beta(state, oe) == 0.07f ? "PASS" : "FAIL <-- 被改掉了");

    // --- 流程 B：点 beta 输入框 -> 键入 0.12 -> 点"添加均线" ---
    L = painter::ComputeParamPanel(state);
    int beta_row = -1;
    for (size_t i = 0; i < state.param_row_bindings.size(); ++i)
        if (state.param_row_bindings[i].param_index == 1) beta_row = (int)i;
    const ParamRowRects& br = L.rows[(size_t)beta_row];
    printf("[B] 点击 beta 输入框 @ (%.0f, %.0f)\n",
           (br.input_x0 + br.input_x1) * 0.5f, (br.input_y0 + br.input_y1) * 0.5f);
    Click(hwnd, (br.input_x0 + br.input_x1) * 0.5f, (br.input_y0 + br.input_y1) * 0.5f);
    printf("[B] 点开后 edit_row=%d text=\"%ls\" beta=%.4f\n", state.param_edit_row,
           state.param_edit_text.c_str(), (double)Beta(state, oe));
    for (wchar_t ch : std::wstring(L"0.12")) TypeChar(hwnd, ch);
    printf("[B] 键入 0.12 后 text=\"%ls\" beta=%.4f\n", state.param_edit_text.c_str(),
           (double)Beta(state, oe));

    L = painter::ComputeParamPanel(state);
    add_row = -1;
    for (size_t i = 0; i < L.rows.size(); ++i)
        if (L.rows[i].has_add) add_row = (int)i;
    const ParamRowRects& ar2 = L.rows[(size_t)add_row];
    Click(hwnd, (ar2.add_x0 + ar2.add_x1) * 0.5f, (ar2.add_y0 + ar2.add_y1) * 0.5f);
    printf("[B] 点追加后 beta=%.4f  %s\n", (double)Beta(state, oe),
           Beta(state, oe) == 0.12f ? "PASS" : "FAIL <-- 被改掉了");

    // --- 流程 C：只点 beta 输入框（清空），再点追加 ---
    L = painter::ComputeParamPanel(state);
    for (size_t i = 0; i < state.param_row_bindings.size(); ++i)
        if (state.param_row_bindings[i].param_index == 1) beta_row = (int)i;
    Click(hwnd, (L.rows[(size_t)beta_row].input_x0 + L.rows[(size_t)beta_row].input_x1) * 0.5f,
          (L.rows[(size_t)beta_row].input_y0 + L.rows[(size_t)beta_row].input_y1) * 0.5f);
    L = painter::ComputeParamPanel(state);
    add_row = -1;
    for (size_t i = 0; i < L.rows.size(); ++i)
        if (L.rows[i].has_add) add_row = (int)i;
    Click(hwnd, (L.rows[(size_t)add_row].add_x0 + L.rows[(size_t)add_row].add_x1) * 0.5f,
          (L.rows[(size_t)add_row].add_y0 + L.rows[(size_t)add_row].add_y1) * 0.5f);
    printf("[C] 点开输入框后直接点追加，beta=%.4f  %s\n", (double)Beta(state, oe),
           Beta(state, oe) == 0.12f ? "PASS" : "FAIL <-- 被改掉了");

    // ================= MA_SLOPE + ma_type=ONE_EURO =================
    const int ms = indicator_catalog::FindByCode(L"MA_SLOPE");
    indicator_manager::ActivateIndicator(state, ms);
    indicator_manager::SetSlotEnum(state, ms, 1, L"ONE_EURO");     // 均线类型
    indicator_manager::SetSlotFromText(state, ms, 2, 0, L"0.07");  // beta
    state.param_panel_catalog = ms;
    L = painter::ComputeParamPanel(state);
    {
        int b_row = -1;
        for (size_t i = 0; i < state.param_row_bindings.size(); ++i)
            if (state.param_row_bindings[i].param_index == 2) b_row = (int)i;
        printf("[MS setup] beta=%.4f rows=%zu beta_row=%d input=(%.0f..%.0f) y=(%.0f..%.0f)\n",
               (double)state.indicator_params[(size_t)ms].slots[2].num, L.rows.size(), b_row,
               b_row >= 0 ? L.rows[(size_t)b_row].input_x0 : -1.f,
               b_row >= 0 ? L.rows[(size_t)b_row].input_x1 : -1.f,
               b_row >= 0 ? L.rows[(size_t)b_row].input_y0 : -1.f,
               b_row >= 0 ? L.rows[(size_t)b_row].input_y1 : -1.f);
    }

    // D：直接点追加
    add_row = -1;
    for (size_t i = 0; i < L.rows.size(); ++i) if (L.rows[i].has_add) add_row = (int)i;
    Click(hwnd, (L.rows[(size_t)add_row].add_x0 + L.rows[(size_t)add_row].add_x1) * 0.5f,
          (L.rows[(size_t)add_row].add_y0 + L.rows[(size_t)add_row].add_y1) * 0.5f);
    printf("[D] MA_SLOPE 点追加后 beta=%.4f  %s\n",
           (double)state.indicator_params[(size_t)ms].slots[2].num,
           state.indicator_params[(size_t)ms].slots[2].num == 0.07f ? "PASS" : "FAIL <-- 被改掉了");

    // E：点 beta 输入框 -> 键入 0.12 -> 回车 -> 点追加
    L = painter::ComputeParamPanel(state);
    int b_row = -1;
    for (size_t i = 0; i < state.param_row_bindings.size(); ++i)
        if (state.param_row_bindings[i].param_index == 2) b_row = (int)i;
    Click(hwnd, (L.rows[(size_t)b_row].input_x0 + L.rows[(size_t)b_row].input_x1) * 0.5f,
          (L.rows[(size_t)b_row].input_y0 + L.rows[(size_t)b_row].input_y1) * 0.5f);
    for (wchar_t ch : std::wstring(L"0.12")) TypeChar(hwnd, ch);
    SendMessage(hwnd, WM_KEYDOWN, VK_RETURN, 0);
    printf("[E] 键入+回车后 beta=%.4f\n", (double)state.indicator_params[(size_t)ms].slots[2].num);
    L = painter::ComputeParamPanel(state);
    add_row = -1;
    for (size_t i = 0; i < L.rows.size(); ++i) if (L.rows[i].has_add) add_row = (int)i;
    Click(hwnd, (L.rows[(size_t)add_row].add_x0 + L.rows[(size_t)add_row].add_x1) * 0.5f,
          (L.rows[(size_t)add_row].add_y0 + L.rows[(size_t)add_row].add_y1) * 0.5f);
    printf("[E] MA_SLOPE 回车后再点追加 beta=%.4f  %s\n",
           (double)state.indicator_params[(size_t)ms].slots[2].num,
           state.indicator_params[(size_t)ms].slots[2].num == 0.12f ? "PASS" : "FAIL <-- 被改掉了");

    // F：点 beta 输入框（清空）-> 直接点追加
    L = painter::ComputeParamPanel(state);
    b_row = -1;
    for (size_t i = 0; i < state.param_row_bindings.size(); ++i)
        if (state.param_row_bindings[i].param_index == 2) b_row = (int)i;
    Click(hwnd, (L.rows[(size_t)b_row].input_x0 + L.rows[(size_t)b_row].input_x1) * 0.5f,
          (L.rows[(size_t)b_row].input_y0 + L.rows[(size_t)b_row].input_y1) * 0.5f);
    L = painter::ComputeParamPanel(state);
    add_row = -1;
    for (size_t i = 0; i < L.rows.size(); ++i) if (L.rows[i].has_add) add_row = (int)i;
    Click(hwnd, (L.rows[(size_t)add_row].add_x0 + L.rows[(size_t)add_row].add_x1) * 0.5f,
          (L.rows[(size_t)add_row].add_y0 + L.rows[(size_t)add_row].add_y1) * 0.5f);
    printf("[F] MA_SLOPE 点开即点追加 beta=%.4f  %s\n",
           (double)state.indicator_params[(size_t)ms].slots[2].num,
           state.indicator_params[(size_t)ms].slots[2].num == 0.12f ? "PASS" : "FAIL <-- 被改掉了");

    DestroyWindow(hwnd);
    return 0;
}
