// 验证副图指标右键命中：在副图里线上/线外各点一下，看 HitTestIndicator 返回什么
#include <cstdio>
#include <cmath>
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

    indicator_manager::ApplyIndicatorList(st, L"VOL,MACD");
    indicator_manager::UpdateIndicators(st);
    indicator_manager::PrepareView(st);
    st.param_panel_catalog = -1;
    painter::DrawChart(st);          // 建 pane_maps

    printf("sub_panes=%zu sub_rects=%zu pane_maps=%zu\n",
           st.sub_panes.size(), st.sub_rects.size(), st.pane_maps.size());
    for (size_t s = 0; s < st.sub_panes.size(); ++s) {
        const ActiveIndicator& it = st.sub_panes[s];
        printf("pane %zu: catalog=%d(%.*ls) rect top=%.0f bottom=%.0f  lines=%zu  map(top=%.0f bottom=%.0f vmin=%.2f vmax=%.2f)\n",
               s, it.catalog, 12, indicator_catalog::At(it.catalog).code,
               st.sub_rects[s].top, st.sub_rects[s].bottom, it.result.lines.size(),
               st.pane_maps[s + 1].top, st.pane_maps[s + 1].bottom,
               (double)st.pane_maps[s + 1].vmin, (double)st.pane_maps[s + 1].vmax);

        const int idx = (st.view().FirstVisibleIndex() + st.view().LastVisibleIndex()) / 2;
        const float x = st.view().IndexToX((float)idx);
        for (size_t k = 0; k < it.result.lines.size() && k < 2; ++k) {
            const std::vector<float>& line = it.result.lines[k];
            if (idx >= (int)line.size()) continue;
            const float v = line[(size_t)idx];
            if (v != v) continue;
            const float y = st.pane_maps[s + 1].ValueToY(v);
            printf("   line %zu @idx %d v=%.3f -> y=%.1f | hit(y)=%d | hit(y+6)=%d | hit(y+20)=%d\n",
                   k, idx, (double)v, (double)y,
                   painter::HitTestIndicator(st, x, y),
                   painter::HitTestIndicator(st, x, y + 6.f),
                   painter::HitTestIndicator(st, x, y + 20.f));
        }
        // 副图正中间（不靠线）
        const float mid_y = (st.sub_rects[s].top + st.sub_rects[s].bottom) * 0.5f;
        printf("   pane 中心 y=%.0f -> hit=%d\n", mid_y, painter::HitTestIndicator(st, x, mid_y));
    }
    return 0;
}
