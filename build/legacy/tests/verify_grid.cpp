// 验证网格条数随窗口高度动态变化 + 右侧刻度值是否与位置自洽
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <string>
#include "AppState.h"
#include "IndicatorCatalog.h"
#include "IndicatorManager.h"
#include "LocalDataLoader.h"
#include "Painter.h"
#include "DrawCommand.h"

int main() {
    AppState& st = AppState::Get();
    KLineSeries bars;
    if (!LoadBaostockCsv("data\\sh000001_daily.csv", bars)) { printf("load fail\n"); return 1; }
    st.PublishMarketData(std::move(bars));
    indicator_manager::ApplyIndicatorList(st, L"VOL");

    for (int h : {480, 720, 1000}) {
        st.client_h = h;
        st.client_w = 1280;
        st.view().SetViewport(st.client_w, st.client_h);
        indicator_manager::LayoutPanes(st, st.client_w, st.client_h);
        indicator_manager::UpdateIndicators(st);
        indicator_manager::PrepareView(st);
        painter::DrawChart(st);

        const float main_h = st.main_pane.bottom - st.main_pane.top;
        const int lines = std::clamp((int)std::lround(main_h / 72.f), 3, 12);
        printf("窗口高 %d: 主图高 %.0f -> 网格 %d 条  主图 y=%.0f..%.0f\n",
               h, main_h, lines, st.main_pane.top, st.main_pane.bottom);
        for (int i = 0; i < lines; ++i) {
            const float y = st.main_pane.top + main_h * (float)(i + 1) / (float)(lines + 1);
            printf("   y=%6.1f  price=%9.2f\n", y, st.view().YToPrice(y));
        }
        // 副图网格数值
        for (size_t sp = 0; sp < st.sub_panes.size(); ++sp) {
            const drawcmd::PaneMapping& mp = st.pane_maps[sp + 1];
            const float sub_h = mp.bottom - mp.top;
            const int n = std::clamp((int)std::lround(sub_h / 72.f), 2, 6);
            printf("   副图 %zu (%.0f..%.0f, h=%.0f) 网格 %d 条:\n", sp, mp.top, mp.bottom, sub_h, n);
            for (int i = 1; i <= n; ++i) {
                const float y = mp.top + sub_h * (float)i / (float)(n + 1);
                printf("      y=%6.1f  value=%.3e\n", y, (double)mp.YToValue(y));
            }
        }
        wchar_t path[64];
        swprintf_s(path, L"shots/grid_%d.png", h);
        painter::DumpFrame(st, path);
    }
    return 0;
}
