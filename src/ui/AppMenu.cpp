#include "AppMenu.h"
#ifdef _WIN32
#include <windows.h>
#endif
#include "IndicatorManager.h"
#include "formula/host/FormulaHost.h"   // formula_host::FormulaState（用户公式右键菜单标题）
#include <string>

namespace app_menu {

plat::MenuHandle Build(AppState& state, plat::InstanceHandle hInst, plat::WindowHandle hwnd) {
    (void)hInst;
    HWND native_hwnd = static_cast<HWND>(hwnd);
    HMENU hMenu = CreateMenu();

    // ---- 数据 ----
    HMENU hData = CreatePopupMenu();
    AppendMenuW(hData, MF_STRING, AppState::kIdReloadData, L"通达信数据源");
    AppendMenuW(hData, MF_STRING, AppState::kIdExportPng, L"导出PNG");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hData, L"数据");

    // ---- 指标（三级：分类 -> 组 -> 指标，对齐参考前端因子库面板）----
    HMENU hInd = CreatePopupMenu();
    state.menu_indicator_groups.clear();
    for (int ci = 0; ci < indicator_catalog::CategoryCount(); ++ci) {
        const indicator_catalog::Category& category = indicator_catalog::CategoryAt(ci);
        HMENU hCategory = CreatePopupMenu();
        for (int gi : category.groups) {
            const indicator_catalog::Group& group = indicator_catalog::GroupAt(gi);
            HMENU hGroup = CreatePopupMenu();
            for (int ei : group.entries) {
                const indicator_catalog::Entry& entry = indicator_catalog::At(ei);
                AppendMenuW(hGroup, MF_STRING, AppState::kIdIndicatorBase + ei, entry.name);
            }
            AppendMenuW(hCategory, MF_POPUP, (UINT_PTR)hGroup, group.title);
            state.menu_indicator_groups.push_back(hGroup);
        }
        AppendMenuW(hInd, MF_POPUP, (UINT_PTR)hCategory, category.title);
    }
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hInd, L"指标");
    state.menu_indicator_root = hInd;

    // ---- 已显示指标 (N)：独立顶层菜单，内容随激活情况重建 ----
    HMENU hAdded = CreatePopupMenu();
    AppendMenuW(hAdded, MF_STRING | MF_DISABLED | MF_GRAYED, 0, L"（无）");
    state.menu_added = hAdded;
    state.menu_added_pos = GetMenuItemCount(hMenu);
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hAdded, L"已显示指标 (0)");

    // ---- AI模型（占位）----
    HMENU hAi = CreatePopupMenu();
    AppendMenuW(hAi, MF_STRING | MF_DISABLED | MF_GRAYED, 0, L"（敬请期待）");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hAi, L"AI模型");

    // ---- 公式：公式管理器 ----
    HMENU hFormula = CreatePopupMenu();
    AppendMenuW(hFormula, MF_STRING, AppState::kIdFormulaManager, L"公式管理器...");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hFormula, L"公式");

    SetMenu(native_hwnd, hMenu);
    state.menu = hMenu;

    indicator_manager::RefreshMenuChecks(state);   // 初始勾选（默认 MA + VOL）
    return hMenu;
}

bool ShowIndicatorContextMenu(AppState& state, plat::WindowHandle hwnd, int catalog, int x, int y) {
    if (catalog < 0 && catalog != AppState::kHitFormula) return false;
    if (hwnd == nullptr) return false;
    HWND native_hwnd = static_cast<HWND>(hwnd);
    indicator_manager::EnsureParams(state);

    HMENU h = CreatePopupMenu();
    // 顶部：当前指标及参数（禁用项，仅提示）
    std::wstring title;
    if (catalog == AppState::kHitFormula) {
        // 用户公式：显示公式名 + 参数（p1=20 之类），与指标口径一致
        const formula_host::FormulaState* f = nullptr;
        if (state.context_formula_index >= 0 &&
            state.context_formula_index < (int)state.formulas.size())
            f = &state.formulas[(size_t)state.context_formula_index];
        const std::string nm = f ? f->def_name : std::string();
        title = std::wstring(nm.begin(), nm.end());
        if (title.empty()) title = L"用户公式";
        else title += L"（用户公式）";
        if (f && !f->user_params.empty()) {
            title += L"  ";
            for (const auto& kv : f->user_params)
                title += std::wstring(kv.first.begin(), kv.first.end()) + L"=" +
                         std::to_wstring((int)kv.second) + L" ";
        }
    } else {
        title = indicator_catalog::ParamTitle(catalog, state.indicator_params[(size_t)catalog]);
    }
    AppendMenuW(h, MF_STRING | MF_DISABLED | MF_GRAYED, 0, title.c_str());
    AppendMenuW(h, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(h, MF_STRING, AppState::kIdModifyParam,     L"修改指标参数");
    AppendMenuW(h, MF_STRING, AppState::kIdDeleteIndicator, L"删除指标");

    POINT pt{ (LONG)x, (LONG)y };
    ClientToScreen(native_hwnd, &pt);
    TrackPopupMenu(h, TPM_LEFTALIGN | TPM_RIGHTBUTTON, pt.x, pt.y, 0, native_hwnd, nullptr);
    DestroyMenu(h);
    return true;
}

void Refresh(AppState& state) {
    indicator_manager::RefreshMenuChecks(state);
}

} // namespace app_menu
