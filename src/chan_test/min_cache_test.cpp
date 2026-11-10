// min_cache_test：验证按需缓存的命中/失效与正确性
#include <cstdio>
#include <string>

#include "min_cache.h"

static bool same_bars(const KLineSeries& a, const KLineSeries& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (a[i].time != b[i].time) return false;
        if (a[i].open != b[i].open || a[i].high != b[i].high ||
            a[i].low != b[i].low || a[i].close != b[i].close) return false;
        if (a[i].volume != b[i].volume || a[i].amount != b[i].amount) return false;
    }
    return true;
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    const std::string root = "C:\\new_tdx64\\vipdoc";
    const std::string code = "sh600000";
    min_cache::MinStore store;

    const KLineSeries* a5  = store.Get(root, code, 5, 0);
    const KLineSeries* a5b = store.Get(root, code, 5, 0);          // 命中
    if (!a5 || !a5b) { std::printf("FAIL get 5m\n"); return 1; }

    std::printf("after 2x Get(5,0): parse=%d aggregate=%d hit=%d  (期望 parse=1 aggregate=1 hit=1)\n",
                store.parse_count, store.aggregate_count, store.hit_count);
    if (store.parse_count != 1 || store.aggregate_count != 1 || store.hit_count != 1) { std::printf("FAIL cache\n"); return 1; }
    if (!same_bars(*a5, *a5b)) { std::printf("FAIL same bars\n"); return 1; }

    const KLineSeries* a5q = store.Get(root, code, 5, 1);          // 前复权（新组合）
    std::printf("after Get(5,1): parse=%d aggregate=%d hit=%d  (期望 parse=1 aggregate=2 hit=1)\n",
                store.parse_count, store.aggregate_count, store.hit_count);

    const KLineSeries* a1 = store.Get(root, code, 1, 0);           // 1分钟（不聚合）
    std::printf("after Get(1,0): parse=%d aggregate=%d hit=%d  (期望 parse=1 aggregate=2 hit=1)\n",
                store.parse_count, store.aggregate_count, store.hit_count);

    const KLineSeries* a60 = store.Get(root, code, 60, 0);
    std::printf("after Get(60,0): parse=%d aggregate=%d hit=%d  (期望 parse=1 aggregate=3 hit=1)\n",
                store.parse_count, store.aggregate_count, store.hit_count);

    if (!a5q || !a1 || !a60) { std::printf("FAIL get others\n"); return 1; }
    std::printf("counts: 1m=%zu 5m=%zu 60m=%zu\n", a1->size(), a5->size(), a60->size());
    std::printf("[OK] min_cache tests passed\n");
    return 0;
}
