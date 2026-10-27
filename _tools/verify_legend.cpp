// 验证副图图例随光标变化：同一帧两个不同光标位置各渲染一张图
#include <cstdio>
#include <string>
#include "AppState.h"
#include "IndicatorCatalog.h"
#include "IndicatorManager.h"
#include "LocalDataLoader.h"
#include "Painter.h"

int main() {
    AppState& st = AppState::Get();
    st.client_w = 1280; st.client_h = 720;
    std::string csv = AppState::GetExeDir() + "\\data\\sh000001_daily.csv";
    KLineSeries bars;
    if (LoadBaostockCsv(csv, bars) && !bars.empty()) st.PublishMarketData(std::move(bars));
    else indicator_manager::GenerateFakeData(st, 500);
    indicator_manager::EnsureParams(st);

    indicator_manager::ActivateIndicator(st, indicator_catalog::FindByCode(L"MACD"));
    indicator_manager::PrepareView(st);
    indicator_manager::ApplyIndicatorList(st, L"VOL,MACD");
    indicator_manager::UpdateIndicators(st);
    indicator_manager::PrepareView(st);
    st.param_panel_catalog = -1;

    const ChartView& v = st.view();
    const int first = v.FirstVisibleIndex();
    const int last  = v.LastVisibleIndex();
    printf("visible %d..%d  bar_w=%.2f\n", first, last, (double)v.BarWidth());
    for (int k = 0; k < 2; ++k) {
        const int idx = first + (last - first) * (k == 0 ? 30 : 70) / 100;
        const float x = v.IndexToX((float)idx);
        st.view().SetCrosshair(x, 100.f);
        wchar_t path[64];
        swprintf_s(path, L"shots/legend_%d.png", k);
        painter::DumpFrame(st, path);
        printf("dump %ls @ index=%d x=%.1f\n", path, idx, (double)x);
    }
    return 0;
}
