// 验证：不断缩小能一直缩到"全部历史都显示"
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
    KLineSeries bars;
    bool loaded = LoadBaostockCsv(AppState::GetExeDir() + "\\..\\data\\sh000001_daily.csv", bars);
    if (!loaded) loaded = LoadBaostockCsv("data\\sh000001_daily.csv", bars);
    if (loaded && !bars.empty()) st.PublishMarketData(std::move(bars));
    else indicator_manager::GenerateFakeData(st, 500);
    indicator_manager::ApplyIndicatorList(st, L"VOL");
    indicator_manager::UpdateIndicators(st);
    indicator_manager::PrepareView(st);

    auto md = st.LockMarketData();
    const int n = md ? (int)md->bars.size() : 0;
    printf("总 K 线数 = %d, 绘图区宽 = %.0f, 当前柱宽 = %.3f, 可见 %d..%d\n",
           n, (double)st.view().PlotWidth(), (double)st.view().BarWidth(),
           st.view().FirstVisibleIndex(), st.view().LastVisibleIndex());

    const float cx = st.view().PlotLeft() + st.view().PlotWidth() * 0.5f;
    int steps = 0;
    while (steps < 200) {
        const float before = st.view().BarWidth();
        st.view().ZoomAtPixel(cx, 1.f / 1.15f);
        ++steps;
        if (st.view().BarWidth() == before) break;      // 已经到底
    }
    printf("缩小 %d 步后：柱宽 = %.4f (理论全显示 %.4f), 可见 %d..%d  (共 %d 根)\n",
           steps, (double)st.view().BarWidth(),
           (double)(st.view().PlotWidth() / n),
           st.view().FirstVisibleIndex(), st.view().LastVisibleIndex(),
           st.view().LastVisibleIndex() - st.view().FirstVisibleIndex() + 1);

    const bool ok = st.view().FirstVisibleIndex() == 0 &&
                    st.view().LastVisibleIndex() == n - 1;
    printf("%s\n", ok ? "[PASS] 全部历史都进入视图" : "[FAIL] 仍有历史未显示");

    // 性能：全历史下每帧构建命令流的耗时（绘制 8748 根 K 线）
    {
        LARGE_INTEGER f, t0, t1;
        QueryPerformanceFrequency(&f);
        QueryPerformanceCounter(&t0);
        const int loops = 10;
        for (int k = 0; k < loops; ++k) painter::DrawChart(st);
        QueryPerformanceCounter(&t1);
        const double ms = (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)f.QuadPart / loops;
        printf("全历史单帧 DrawChart 耗时 = %.2f ms (8748 根)\n", ms);
    }

    painter::DumpFrame(st, L"shots/zoom_all.png");
    printf("已渲染 shots/zoom_all.png\n");

    // 放大到 2001-10 看成交量异常是否已消除
    {
        int target = -1;
        auto snap = st.LockMarketData();
        for (int i = 0; i < (int)snap->bars.size(); ++i) {
            if (snap->bars[(size_t)i].time == 20011023LL) { target = i; break; }
        }
        if (target >= 0) {
            st.view().ZoomToIndexRange((float)(target - 60), (float)(target + 60));
            printf("2001-10-23 附近：柱宽=%.2f 可见 %d..%d  当日量=%.3f 亿股\n",
                   (double)st.view().BarWidth(), st.view().FirstVisibleIndex(),
                   st.view().LastVisibleIndex(),
                   (double)snap->bars[(size_t)target].volume / 1e8);
            painter::DumpFrame(st, L"shots/zoom_2001.png");
        }
    }
    return ok ? 0 : 1;
}
