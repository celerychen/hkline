#include "AppMenu.h"
#include "IndicatorManager.h"
#include <string>

namespace app_menu {

HMENU Build(AppState& state, HINSTANCE hInst, HWND hwnd) {
    (void)hInst;
    HMENU hMenu = CreateMenu();

    // ---- 数据 ----
    HMENU hData = CreatePopupMenu();
    AppendMenuW(hData, MF_STRING, AppState::kIdReloadData, L"重新加载数据");
    AppendMenuW(hData, MF_STRING, AppState::kIdExportPng, L"导出PNG");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hData, L"数据");

    // ---- 指标（按目录动态生成；勾选状态表示该指标当前是否显示）----
    HMENU hInd = CreatePopupMenu();
    const int nInd = indicator_catalog::Count();
    for (int i = 0; i < nInd; ++i) {
        const indicator_catalog::Entry& e = indicator_catalog::At(i);
        std::wstring label = std::wstring(e.code) + L"  " + e.name;
        AppendMenuW(hInd, MF_STRING, AppState::kIdIndicatorBase + i, label.c_str());
    }
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hInd, L"指标");

    // ---- AI模型（占位）----
    HMENU hAi = CreatePopupMenu();
    AppendMenuW(hAi, MF_STRING | MF_DISABLED | MF_GRAYED, 0, L"（敬请期待）");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hAi, L"AI模型");

    SetMenu(hwnd, hMenu);
    state.menu = hMenu;
    state.menu_indicators = hInd;

    indicator_manager::RefreshMenuChecks(state);   // 初始勾选（默认 MA + VOL）
    return hMenu;
}

} // namespace app_menu
