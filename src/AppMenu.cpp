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

bool ShowIndicatorContextMenu(AppState& state, HWND hwnd, int catalog, int x, int y) {
    if (catalog < 0 || hwnd == nullptr) return false;
    indicator_manager::EnsureParams(state);

    HMENU h = CreatePopupMenu();
    // 顶部：当前指标及参数（禁用项，仅提示）
    const std::wstring title =
        indicator_catalog::ParamTitle(catalog, state.indicator_params[(size_t)catalog]);
    AppendMenuW(h, MF_STRING | MF_DISABLED | MF_GRAYED, 0, title.c_str());
    AppendMenuW(h, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(h, MF_STRING, AppState::kIdModifyParam,     L"修改指标参数");
    AppendMenuW(h, MF_STRING, AppState::kIdDeleteIndicator, L"删除指标");

    POINT pt{ (LONG)x, (LONG)y };
    ClientToScreen(hwnd, &pt);
    TrackPopupMenu(h, TPM_LEFTALIGN | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(h);
    return true;
}

} // namespace app_menu
