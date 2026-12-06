// 验证 Esc：
//   1) 参数面板打开（非编辑态）-> Esc 关闭
//   2) 点开输入框但没输入 -> Esc 直接关面板
//   3) 编辑态输入过内容 -> Esc 回滚且面板保留 -> 再 Esc 关闭
//   4) 键盘精灵 -> Esc 关闭
// 全程走真实窗口消息（SendMessage WM_KEYDOWN / WM_LBUTTONDOWN / WM_CHAR）
#include <cstdio>
#include <string>
#include <cmath>
#include <windows.h>
#include <windowsx.h>
#include "AppState.h"
#include "IndicatorCatalog.h"
#include "IndicatorManager.h"
#include "InputController.h"
#include "KeyboardWizard.h"
#include "LocalDataLoader.h"
#include "Painter.h"

static LRESULT CALLBACK WP(HWND h, UINT m, WPARAM w, LPARAM l) {
    return input_controller::HandleMessage(h, m, w, l);
}

static void Click(HWND h, float x, float y) {
    LPARAM lp = MAKELPARAM((int)x, (int)y);
    SendMessage(h, WM_LBUTTONDOWN, MK_LBUTTON, lp);
    SendMessage(h, WM_LBUTTONUP, 0, lp);
}
static void Esc(HWND h) { SendMessage(h, WM_KEYDOWN, (WPARAM)VK_ESCAPE, 0); }
static void TypeChar(HWND h, wchar_t ch) { SendMessage(h, WM_CHAR, (WPARAM)ch, 0); }

static int g_pass = 0, g_fail = 0;
static void Check(bool ok, const char* name) {
    printf("%s  %s\n", ok ? "[PASS]" : "[FAIL]", name);
    if (ok) ++g_pass; else ++g_fail;
}

int main() {
    AppState& st = AppState::Get();
    WNDCLASSA wc{};
    wc.lpfnWndProc  = WP;
    wc.hInstance    = GetModuleHandleA(nullptr);
    wc.lpszClassName = "EscTestWnd";
    RegisterClassA(&wc);
    HWND h = CreateWindowExA(0, wc.lpszClassName, "t", WS_OVERLAPPEDWINDOW,
                             0, 0, 1280, 720, nullptr, nullptr, wc.hInstance, nullptr);
    st.hwnd = h; st.client_w = 1280; st.client_h = 720;

    KLineSeries bars;
    if (LoadBaostockCsv("data\\sh000001_daily.csv", bars) && !bars.empty())
        st.PublishMarketData(std::move(bars));
    indicator_manager::EnsureParams(st);

    const int macd = indicator_catalog::FindByCode(L"MACD");
    indicator_manager::ActivateIndicator(st, macd);

    // 找一个数值型（Int/Float）参数行，用来做"输入内容"的测试
    auto find_num_row = [&]() -> int {
        st.param_panel_catalog = macd;          // 必须先打开面板，ComputeParamPanel 才会填 bindings
        painter::ComputeParamPanel(st);
        for (size_t i = 0; i < st.param_row_bindings.size(); ++i) {
            const int kind = st.param_row_bindings[i].kind;
            if (kind == (int)indicator_catalog::ParamType::Int ||
                kind == (int)indicator_catalog::ParamType::Float)
                return (int)i;
        }
        return -1;
    };
    auto click_row = [&](int row) {
        painter::ComputeParamPanel(st);
        ParamPanelLayout L = painter::ComputeParamPanel(st);
        Click(h, (L.rows[(size_t)row].input_x0 + L.rows[(size_t)row].input_x1) * 0.5f,
                 (L.rows[(size_t)row].input_y0 + L.rows[(size_t)row].input_y1) * 0.5f);
    };

    // ---- 场景 1：面板打开（非编辑态）-> Esc 关闭 ----
    st.param_panel_catalog = macd;
    Esc(h);
    Check(st.param_panel_catalog < 0, "场景1 参数面板打开时 Esc 直接关闭");

    // ---- 场景 2：点开输入框但没输入 -> Esc 直接关面板 ----
    const int row = find_num_row();
    printf("       数值参数行 = %d\n", row);
    st.param_panel_catalog = macd;
    click_row(row);
    Check(st.param_edit_row >= 0, "场景2a 点击输入框进入编辑态");
    Esc(h);
    Check(st.param_panel_catalog < 0, "场景2b 未输入任何内容时 Esc 直接关面板（省一次按键）");

    // ---- 场景 3：输入过内容 -> Esc 回滚 + 面板保留 -> 再 Esc 关闭 ----
    st.param_panel_catalog = macd;
    click_row(row);
    const AppState::ParamRowBinding& binding = st.param_row_bindings[(size_t)st.param_edit_row];
    const float before = st.indicator_params[(size_t)macd].slots[(size_t)binding.param_index].num;
    TypeChar(h, L'7');
    TypeChar(h, L'7');
    Check(st.param_edit_any, "场景3a 编辑态有改动（param_edit_any）");
    Esc(h);
    Check(st.param_edit_row < 0 && st.param_panel_catalog >= 0,
          "场景3b Esc 取消编辑但面板保留");
    Check(st.indicator_params[(size_t)macd].slots[(size_t)binding.param_index].num == before,
          "场景3c Esc 把值回滚到编辑前（不是写死成 77）");
    Esc(h);
    Check(st.param_panel_catalog < 0, "场景3d 再按一次 Esc 关闭面板");

    // ---- 场景 4：键盘精灵 -> Esc 关闭 ----
    st.param_panel_catalog = -1;
    keyboard_wizard::HandleCommandChar(st, L'M');
    Check(st.palette_active, "场景4a 敲字母唤起键盘精灵");
    Esc(h);
    Check(!st.palette_active && st.palette_text.empty() && st.palette_matches.empty(),
          "场景4b Esc 关闭键盘精灵并清空输入");

    // ---- 场景 5：精灵与面板同时开 -> 先关精灵，再关面板 ----
    st.param_panel_catalog = macd;
    keyboard_wizard::HandleCommandChar(st, L'M');
    Esc(h);
    Check(!st.palette_active && st.param_panel_catalog >= 0, "场景5a 先关键盘精灵、面板保留");
    Esc(h);
    Check(st.param_panel_catalog < 0, "场景5b 再 Esc 关掉参数面板");

    printf("\n合计 PASS=%d FAIL=%d\n", g_pass, g_fail);
    DestroyWindow(h);
    return g_fail == 0 ? 0 : 1;
}
