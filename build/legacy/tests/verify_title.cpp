// 打印各指标的标题（ParamTitle）：确认 MACD 不再出现"年化"
#include <cstdio>
#include "AppState.h"
#include "IndicatorCatalog.h"
#include "IndicatorManager.h"

static void Show(AppState& st, int idx, const char* tag) {
    const indicator_catalog::ParamSet& set = st.indicator_params[(size_t)idx];
    const std::wstring title = indicator_catalog::ParamTitle(idx, set);
    printf("%-14ls [%s] %ls\n", indicator_catalog::At(idx).code, tag, title.c_str());
}

int main() {
    AppState& st = AppState::Get();
    indicator_manager::EnsureParams(st);
    for (int i = 0; i < indicator_catalog::Count(); ++i) Show(st, i, "默认");

    const int macd = indicator_catalog::FindByCode(L"MACD");
    indicator_manager::SetSlotEnum(st, macd, 3, L"ONE_EURO");
    Show(st, macd, "ma_type=ONE_EURO");
    indicator_manager::SetSlotBool(st, macd, 6, true);
    Show(st, macd, "ma_type=ONE_EURO + ATR归一化");

    const int yz = indicator_catalog::FindByCode(L"YZ_VOLATILITY");
    Show(st, yz, "annualize=false");
    indicator_manager::SetSlotBool(st, yz, 1, true);
    Show(st, yz, "annualize=true");
    return 0;
}
