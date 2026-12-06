// 专项：beta 设为 0.0005（<0.001）后离开输入框，值是否真的被清零
#include <cstdio>
#include <cmath>
#include <string>
#include <windows.h>
#include <windowsx.h>
#include "AppState.h"
#include "IndicatorCatalog.h"
#include "IndicatorManager.h"
#include "InputController.h"
#include "Painter.h"
#include "LocalDataLoader.h"

static LRESULT CALLBACK WP(HWND h, UINT m, WPARAM w, LPARAM l) { return input_controller::HandleMessage(h, m, w, l); }
static void Click(HWND h, float x, float y) {
    LPARAM lp = MAKELPARAM((int)x, (int)y);
    SendMessage(h, WM_LBUTTONDOWN, MK_LBUTTON, lp);
    SendMessage(h, WM_LBUTTONUP, 0, lp);
}
int main() {
    AppState& st = AppState::Get();
    WNDCLASSA wc{}; wc.lpfnWndProc = WP; wc.hInstance = GetModuleHandleA(nullptr);
    wc.lpszClassName = "BetaSmallWnd"; RegisterClassA(&wc);
    HWND h = CreateWindowExA(0, wc.lpszClassName, "t", WS_OVERLAPPEDWINDOW, 0,0,1280,720,
                             nullptr, nullptr, wc.hInstance, nullptr);
    st.hwnd = h; st.client_w = 1280; st.client_h = 720;
    {
        std::string csv = AppState::GetExeDir() + "\\data\\sh000001_daily.csv";
        KLineSeries bars;
        if (LoadBaostockCsv(csv, bars) && !bars.empty()) st.PublishMarketData(std::move(bars));
        else indicator_manager::GenerateFakeData(st, 500);
    }
    indicator_manager::EnsureParams(st);
    const int oe = indicator_catalog::FindByCode(L"ONE_EURO");
    indicator_manager::ActivateIndicator(st, oe);
    st.param_panel_catalog = oe;

    auto beta = [&]() { return st.indicator_params[(size_t)oe].slots[1].num; };
    auto row_of_beta = [&]() {
        for (size_t i = 0; i < st.param_row_bindings.size(); ++i)
            if (st.param_row_bindings[i].param_index == 1) return (int)i;
        return -1;
    };

    ParamPanelLayout L = painter::ComputeParamPanel(st);
    int br = row_of_beta();
    Click(h, (L.rows[br].input_x0 + L.rows[br].input_x1) * 0.5f,
             (L.rows[br].input_y0 + L.rows[br].input_y1) * 0.5f);
    for (wchar_t ch : std::wstring(L"0.0005")) SendMessage(h, WM_CHAR, (WPARAM)ch, 0);
    printf("键入 0.0005 后      beta=%.8f\n", (double)beta());

    // 点图表空白处离开输入框
    Click(h, 300.f, 300.f);
    printf("点图表离开后        beta=%.8f  %s\n", (double)beta(),
           beta() > 0.f ? "值还在" : "被清零");

    // 再点回车提交一次
    L = painter::ComputeParamPanel(st);
    br = row_of_beta();
    Click(h, (L.rows[br].input_x0 + L.rows[br].input_x1) * 0.5f,
             (L.rows[br].input_y0 + L.rows[br].input_y1) * 0.5f);
    for (wchar_t ch : std::wstring(L"0.0005")) SendMessage(h, WM_CHAR, (WPARAM)ch, 0);
    SendMessage(h, WM_KEYDOWN, VK_RETURN, 0);
    printf("键入后回车          beta=%.8f  %s\n", (double)beta(), beta() > 0.f ? "值还在" : "被清零");

    // 把面板渲染成 PNG，直接看显示值
    st.param_panel_catalog = oe;
    st.param_edit_row = -1;
    painter::ComputeParamPanel(st);
    painter::DumpFrame(st, L"shots/beta_small.png");
    printf("已渲染 shots/beta_small.png (beta=%.6f)\n", (double)beta());

    DestroyWindow(h);
    return 0;
}
