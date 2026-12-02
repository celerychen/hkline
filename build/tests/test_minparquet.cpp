#include "min_parquet.h"
#include <algorithm>
#include <cstdio>
#include <map>

int main(int argc, char** argv) {
    const char* root = argc > 1 ? argv[1] : "D:/BaiduNetdiskDownload/1min_by_symbol";
    const char* code = argc > 2 ? argv[2] : "sz000001";
    KLineSeries bars;
    const bool ok = min_parquet::LoadArchiveMinute(root, code, bars);
    printf("code=%s ok=%d bars=%zu\n", code, (int)ok, bars.size());
    if (!ok || bars.empty()) return 1;
    std::map<int64_t, int> perday;
    int has930 = 0;
    for (const auto& b : bars) {
        ++perday[b.time / 10000];
        if (b.time % 10000 == 930) ++has930;
    }
    int minc = 1 << 30, maxc = 0, d240 = 0;
    for (const auto& kv : perday) {
        minc = std::min(minc, kv.second);
        maxc = std::max(maxc, kv.second);
        if (kv.second == 240) ++d240;
    }
    printf("days=%zu min/day=%d max/day=%d days240=%d has930=%d\n",
           perday.size(), minc, maxc, d240, has930);
    const auto& f = bars.front();
    const auto& l = bars.back();
    printf("first t=%lld o=%.3f h=%.3f l=%.3f c=%.3f v=%.0f a=%.0f\n",
           (long long)f.time, f.open, f.high, f.low, f.close, f.volume, f.amount);
    printf("last  t=%lld o=%.3f h=%.3f l=%.3f c=%.3f v=%.0f a=%.0f\n",
           (long long)l.time, l.open, l.high, l.low, l.close, l.volume, l.amount);
    return 0;
}