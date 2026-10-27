// 复现：数据菜单 -> 导出PNG 是否导致进程崩溃
#include <cstdio>
#include <string>
#include <windows.h>
#include "AppState.h"
#include "IndicatorCatalog.h"
#include "IndicatorManager.h"
#include "InputController.h"
#include "Painter.h"

static LRESULT CALLBACK WP(HWND h, UINT m, WPARAM w, LPARAM l) { return input_controller::HandleMessage(h, m, w, l); }

int main() {
    AppState& st = AppState::Get();
    WNDCLASSA wc{}; wc.lpfnWndProc = WP; wc.hInstance = GetModuleHandleA(nullptr);
    wc.lpszClassName = "ExportTestWnd"; RegisterClassA(&wc);
    HWND h = CreateWindowExA(0, wc.lpszClassName, "t", WS_OVERLAPPEDWINDOW, 0,0,1280,720,
                             nullptr, nullptr, wc.hInstance, nullptr);
    st.hwnd = h; st.client_w = 1280; st.client_h = 720;
    st.renderer().Init(h);                 // 窗口渲染器就绪（等价于真实运行时）

    const std::wstring png = L"_tools\\export_test.png";
    DeleteFileW(png.c_str());
    printf("[before] 发送 WM_COMMAND kIdExportPng ...\n");
    fflush(stdout);
    SendMessage(h, WM_COMMAND, (WPARAM)AppState::kIdExportPng, 0);
    printf("[after ] 进程还活着，SendMessage 已返回\n");
    fflush(stdout);

    const DWORD attr = GetFileAttributesW(png.c_str());
    printf("[check ] 直接调用 DumpFrame:/n");
    const int rc = painter::DumpFrame(st, png);
    printf("          rc=%d 文件存在=%d\n", rc, attr != INVALID_FILE_ATTRIBUTES ? 1 : 0);

    st.renderer().Shutdown();
    DestroyWindow(h);
    return 0;
}
