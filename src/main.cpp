// ============================================================
// 路线 B 骨架主程序：Win32 + Direct2D（入口 / 启动 / 消息转发）
// 功能实现分散到：
//   AppState（全局状态封装）  IndicatorManager（指标生命周期）
//   KeyboardWizard（键盘精灵）Painter（绘图指令 + 渲染）
//   InputController（窗口消息分发）
// ============================================================
#include <windows.h>
#include <windowsx.h>
#include <cwctype>
#include <string>
#include <vector>

#include "AppState.h"
#include "IndicatorManager.h"
#include "KeyboardWizard.h"
#include "Painter.h"
#include "InputController.h"
#include "IndicatorCatalog.h"
#include "LocalDataLoader.h"

// 窗口过程：仅做 C 回调转发
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    return input_controller::HandleMessage(hwnd, msg, wp, lp);
}

// ============================================================
// 命令行：--dump <png>   --indicators VOL,KDJ,MACD   --keys ...   --palette ...
// ============================================================
static bool ParseDumpPath(std::wstring& out_path) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, L"--dump") : nullptr;
    if (pos == nullptr) return false;
    pos += 6;
    while (*pos == L' ' || *pos == L'\t') ++pos;
    if (*pos == L'\0') return false;
    if (*pos == L'"') {
        ++pos;
        const wchar_t* end = wcschr(pos, L'"');
        if (end == nullptr) return false;
        out_path.assign(pos, end);
    } else {
        const wchar_t* end = pos;
        while (*end != L'\0' && *end != L' ' && *end != L'\t') ++end;
        out_path.assign(pos, end);
    }
    return !out_path.empty();
}

static bool ParseIndicatorList(std::wstring& out_list) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, L"--indicators") : nullptr;
    if (pos == nullptr) return false;
    pos += 12;
    while (*pos == L' ' || *pos == L'\t') ++pos;
    if (*pos == L'\0') return false;
    const wchar_t* end = pos;
    while (*end != L'\0' && *end != L' ' && *end != L'\t') ++end;
    out_list.assign(pos, end);
    return !out_list.empty();
}

static bool ParseKeys(std::wstring& out_keys) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, L"--keys") : nullptr;
    if (pos == nullptr) return false;
    pos += 6;
    while (*pos == L' ' || *pos == L'\t') ++pos;
    if (*pos == L'\0') return false;
    const wchar_t* end = pos;
    while (*end != L'\0' && *end != L' ' && *end != L'\t') ++end;
    out_keys.assign(pos, end);
    return !out_keys.empty();
}

static bool ParsePaletteText(std::wstring& out_text) {
    const wchar_t* cmd = GetCommandLineW();
    const wchar_t* pos = (cmd != nullptr) ? wcsstr(cmd, L"--palette") : nullptr;
    if (pos == nullptr) return false;
    pos += 9;
    while (*pos == L' ' || *pos == L'\t') ++pos;
    if (*pos == L'\0') return false;
    const wchar_t* end = pos;
    while (*end != L'\0' && *end != L' ' && *end != L'\t') ++end;
    out_text.assign(pos, end);
    return !out_text.empty();
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    AppState& state = AppState::Get();

    std::wstring dump_path;
    std::wstring indicator_list;
    std::wstring palette_text;
    std::wstring keys;
    const bool dump_mode     = ParseDumpPath(dump_path);
    const bool has_indicators = ParseIndicatorList(indicator_list);
    const bool has_palette   = ParsePaletteText(palette_text);
    const bool has_keys      = ParseKeys(keys);

    // 加载本地数据；失败则生成假数据降级
    std::string csvPath = AppState::GetExeDir() + "\\data\\sh000001_daily.csv";
    KLineSeries loaded;
    if (LoadBaostockCsv(csvPath, loaded) && !loaded.empty()) {
        state.PublishMarketData(std::move(loaded));
    } else {
        indicator_manager::GenerateFakeData(state, 500);
        if (!dump_mode)
            MessageBoxA(nullptr, ("CSV load failed: " + csvPath).c_str(), "Data", MB_ICONWARNING);
    }

    // 默认：主图叠加 MA，子图 [VOL]
    state.overlay.catalog = indicator_catalog::FindByCode(L"MA");
    {
        ActiveIndicator vol;
        vol.catalog = indicator_catalog::FindByCode(L"VOL");
        state.sub_panes.push_back(std::move(vol));
    }

    // 初始化各指标默认参数（跨激活保持；键盘精灵也用它）
    const int nParam = indicator_catalog::Count();
    state.indicator_params.assign((size_t)nParam, {});
    for (int i = 0; i < nParam; ++i) {
        const auto schema = indicator_catalog::ParamSchema(i);
        for (const auto& s : schema) state.indicator_params[(size_t)i].push_back(s.def);
    }

    indicator_manager::UpdateIndicators(state);
    if (has_indicators) indicator_manager::ApplyIndicatorList(state, indicator_list);
    indicator_manager::PrepareView(state);

    // 参数面板默认聚焦当前主图指标（MA）
    state.param_panel_catalog = (state.overlay.catalog >= 0) ? state.overlay.catalog
                              : (state.sub_panes.empty() ? -1 : state.sub_panes[0].catalog);

    if (has_keys) {                       // 自动化验证：按真实键盘路径回放按键
        for (wchar_t ch : keys) keyboard_wizard::HandleCommandChar(state, ch);
        keyboard_wizard::HandleCommandChar(state, L'\r');         // 回车确认
    }

    if (has_palette) {                    // 仅用于截图/演示：预置键盘精灵的输入内容
        keyboard_wizard::PaletteOpen(state);
        for (wchar_t ch : palette_text) state.palette_text.push_back((wchar_t)std::towupper(ch));
        keyboard_wizard::PaletteRefresh(state);
    }

    if (dump_mode) return painter::DumpFrame(state, dump_path);

    const wchar_t* cls = L"KLineChartWnd";
    WNDCLASS wc{};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = cls;
    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(0, cls, L"KLine Engine (Route B / Direct2D + 键盘精灵)",
                               WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                               1280, 720, nullptr, nullptr, hInst, nullptr);
    if (!hwnd) return 1;

    if (!state.renderer().Init(hwnd)) {
        MessageBox(hwnd, L"Direct2D 初始化失败", L"Error", MB_ICONERROR);
        return 1;
    }

    state.hwnd = hwnd;
    indicator_manager::UpdateWindowTitle(state);

    // 菜单栏：数据 / 指标 / AI模型
    HMENU hMenu = CreateMenu();
    HMENU hData = CreatePopupMenu();
    AppendMenuW(hData, MF_STRING, AppState::kIdReloadData, L"重新加载数据");
    AppendMenuW(hData, MF_STRING, AppState::kIdExportPng, L"导出PNG");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hData, L"数据");

    HMENU hInd = CreatePopupMenu();
    const int nInd = indicator_catalog::Count();
    for (int i = 0; i < nInd; ++i) {
        const indicator_catalog::Entry& e = indicator_catalog::At(i);
        std::wstring label = std::wstring(e.code) + L"  " + e.name;
        AppendMenuW(hInd, MF_STRING, AppState::kIdIndicatorBase + i, label.c_str());
    }
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hInd, L"指标");

    HMENU hAi = CreatePopupMenu();
    AppendMenuW(hAi, MF_STRING | MF_DISABLED | MF_GRAYED, 0, L"（敬请期待）");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hAi, L"AI模型");

    SetMenu(hwnd, hMenu);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    state.renderer().Shutdown();
    return 0;
}
