#include "min_cache.h"
#include "min_parquet.h"

#include <cstdio>

int main(int argc, char** argv) {
    const char* archive = argc > 1 ? argv[1] : "D:\\BaiduNetdiskDownload\\1min_by_symbol";
    const char* vipdoc  = argc > 2 ? argv[2] : "C:\\new_tdx64\\vipdoc";
    const char* code    = argc > 3 ? argv[3] : "sz000001";

    KLineSeries arch;
    const bool aok = min_parquet::LoadArchiveMinute(archive, code, arch);
    printf("archive ok=%d bars=%zu last=%lld\n", (int)aok, arch.size(),
           arch.empty() ? -1LL : (long long)arch.back().time);

    min_cache::MinStore st;
    const KLineSeries* m = st.Get(vipdoc, archive, code, 1, 0);
    if (!m) {
        printf("merged: nullptr\n");
        return 1;
    }
    const Bar& l = m->back();
    printf("merged bars=%zu last=%lld o=%.3f h=%.3f l=%.3f c=%.3f v=%.0f a=%.0f\n",
           m->size(), (long long)l.time, l.open, l.high, l.low, l.close, l.volume, l.amount);
    if (!arch.empty() && m->size() > arch.size()) {
        const Bar& t = (*m)[arch.size()];
        printf("tail first t=%lld o=%.3f h=%.3f l=%.3f c=%.3f v=%.0f a=%.0f\n",
               (long long)t.time, t.open, t.high, t.low, t.close, t.volume, t.amount);
        printf("appended=%zu\n", m->size() - arch.size());
    } else {
        printf("appended=0\n");
    }
    if (argc > 4) {                       // 可选：打印指定时间(YYYYMMDDHHMM)的合并后 bar
        const int64_t at = atoll(argv[4]);
        for (const auto& b : *m) {
            if (b.time == at) {
                printf("at %lld: o=%.3f h=%.3f l=%.3f c=%.3f v=%.0f a=%.0f\n",
                       (long long)b.time, b.open, b.high, b.low, b.close, b.volume, b.amount);
                break;
            }
        }
    }
    printf("parses=%d tail_appends=%d hits=%d\n", st.parse_count, st.tail_append_count, st.hit_count);

    st.Get(vipdoc, archive, code, 1, 0);   // 二次调用应命中原缓存
    printf("after 2nd: parses=%d tail_appends=%d hits=%d\n",
           st.parse_count, st.tail_append_count, st.hit_count);

    // ---- Preload：换股后预载，切分钟零解析 ----
    min_cache::MinStore p2;
    p2.Preload(vipdoc, archive, code);
    printf("preload: cached=%d parses=%d\n", p2.cached_raw_count(), p2.parse_count);
    const KLineSeries* g = p2.Get(vipdoc, archive, code, 1, 0);
    printf("after preload+Get: ok=%d bars=%zu parses=%d (expect 1)\n",
           (int)(g != nullptr), g ? g->size() : 0, p2.parse_count);

    // ---- 淘汰：预载 5 支后 raw_ 不超过 3 ----
    min_cache::MinStore p3;
    const char* many[] = { "sz000001", "sh600000", "sz300750", "sh601398", "sz000002" };
    for (const char* c : many) p3.Preload(vipdoc, archive, c);
    printf("eviction: cached=%d (expect <=3)\n", p3.cached_raw_count());
    return 0;
}