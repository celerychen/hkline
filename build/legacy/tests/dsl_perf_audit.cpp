// ============================================================
// DSL 求值效率审查：分配次数 + 内存流量 + 耗时
// ------------------------------------------------------------
// 目的：定位"重复 copy / 重复计算"的实际来源。
// 方法：
//   1) 全局分配计数器（重载 operator new/delete，统计 vector 分配次数与字节）
//   2) 对每条典型公式测：分配次数、分配字节、耗时
//   3) 拆解：单节点 vs 多节点，看增长是否与 AST 节点数成正比
// ============================================================
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <string>
#include <vector>
#include <new>
#include <map>

#include "dsl/Ast.h"
#include "dsl/Evaluator.h"
#include "dsl/Parser.h"
#include "indicators/fiv_ts/ohlc.h"
#include "dsl/Evaluator.h"

using namespace dsl;

// ---------------- 全局分配计数器 ----------------
static int g_pass = 0, g_fail = 0;
static long long g_alloc_count = 0;
static long long g_alloc_bytes = 0;
static bool     g_counting    = false;

// 记录每次分配的大小（用于区分"长 buffer"与"小对象"）
//
// **必须用固定数组**：若用 std::vector，push_back 会再调 operator new →
// 无限递归 → 栈溢出崩溃。（踩过）
static const int kMaxSizes = 64;
static size_t  g_sizes[kMaxSizes];
static int     g_size_count = 0;

// 分配点的标签由 Evaluator 通过 dsl::g_alloc_phase 设置

void* operator new(size_t sz) {
    if (g_counting) {
        ++g_alloc_count;
        g_alloc_bytes += (long long)sz;
        if (g_size_count < kMaxSizes) {
            g_sizes[g_size_count] = sz;
            ++g_size_count;
        }
    }
    void* p = std::malloc(sz ? sz : 1);
    if (!p) throw std::bad_alloc();
    return p;
}
void* operator new[](size_t sz) { return operator new(sz); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }
void operator delete[](void* p, size_t) noexcept { std::free(p); }

// ---------------- 测试行情 ----------------
static Frame MakeFrame(int n) {
    Frame f;
    f.date.resize((size_t)n);
    f.open.resize((size_t)n);
    f.high.resize((size_t)n);
    f.low.resize((size_t)n);
    f.close.resize((size_t)n);
    f.volume.resize((size_t)n);
    f.amount.resize((size_t)n);
    float v = 10.f;
    for (int i = 0; i < n; ++i) {
        v += ((float)((i * 37) % 100) / 100.f - 0.5f) * 0.8f;
        f.date[(size_t)i]   = "2026-01-01";
        f.close[(size_t)i]  = v;
        f.open[(size_t)i]   = v;
        f.high[(size_t)i]   = v + 0.2f;
        f.low[(size_t)i]    = v - 0.2f;
        f.volume[(size_t)i] = 1000.0;
        f.amount[(size_t)i] = 10000.0;
    }
    return f;
}

struct Stat {
    long long allocs = 0;
    long long bytes  = 0;
    size_t sizes[kMaxSizes];
    int    size_count = 0;
    double   us     = 0.0;
    bool     ok     = false;
    std::string err;
};

static Stat Run(const Frame& f, const std::string& src, int reps = 50) {
    Stat st;
    Formula fo;
    ParseError pe;
    if (!ParseSource(src, fo, pe)) { st.err = "语法: " + pe.message; return st; }

    EvalResult er;
    Evaluator ev(f, fo);

    // 预热（不计分配）
    g_counting = false;
    if (!ev.Run(er)) { st.err = er.message; return st; }

    // 复用同一个 Evaluator（真实场景下求值器会被复用；每次新建则池每次都重建）
    g_alloc_count = 0;
    g_alloc_bytes = 0;
    g_size_count = 0;
    g_counting = true;
    const auto t0 = std::chrono::steady_clock::now();
    for (int r = 0; r < reps; ++r) {
        EvalResult er2;
        ev.Run(er2);
    }
    const auto t1 = std::chrono::steady_clock::now();
    g_counting = false;

    st.allocs = g_alloc_count / reps;
    st.bytes  = g_alloc_bytes / reps;
    st.size_count = g_size_count;
    for (int i = 0; i < g_size_count && i < kMaxSizes; ++i) st.sizes[i] = g_sizes[i];
    st.us     = std::chrono::duration<double, std::micro>(t1 - t0).count() / reps;
    st.ok     = true;
    return st;
}

int main() {
    const int N = 2000;
    const Frame f = MakeFrame(N);

    std::printf("=== DSL 求值效率审查（n=%d 根）===\n", N);
    std::printf("  %-42s %8s %10s %10s\n", "公式", "分配次数", "分配字节", "耗时us");
    std::printf("  %s\n", "----------------------------------------------------------");

    struct Case { const char* src; const char* note; };
    const Case cases[] = {
        { "A:1;",                          "最小（常量输出）" },
        { "A:CLOSE;",                      "单变量拷贝" },
        { "A:MA(CLOSE,5);",                "MA 一个节点" },
        { "A:MA(MA(CLOSE,5),5);",          "MA 嵌套两层" },
        { "A:MA(MA(MA(CLOSE,5),5),5);",    "MA 嵌套三层" },
        { "A:CROSS(MA(CLOSE,5),MA(CLOSE,10));", "CROSS 两参数" },
        { "A:IF(CLOSE>OPEN,CLOSE,OPEN);",  "IF 三参数" },
        { "A1:=MA(CLOSE,5);A2:=MA(A1,10);A:MA(A2,20);", "三语句链" },
        { "A:HHV(CLOSE,20);",              "HHV" },
        { "A:STD(CLOSE,20);",              "STD" },
        { "A:EMA(CLOSE,12);",              "EMA" },
        { "A:COUNT(CLOSE>OPEN,10);",       "COUNT" },
        { "A:REF(CLOSE,1);",               "REF" },
        { "A:SUM(CLOSE,20);",              "SUM" },
        { "A:MAX(CLOSE,OPEN);",            "MAX 二参数" },
    };

    for (const auto& c : cases) {
        const Stat st = Run(f, c.src);
        if (!st.ok) { std::printf("  %-42s  [FAIL] %s\n", c.src, st.err.c_str()); continue; }
        std::printf("  %-42s %8lld %10lld %10.2f\n", c.src, st.allocs, st.bytes, st.us);
    }

    // ---- 效率断言（回归门禁）----
    std::printf("\n=== 效率断言 ===\n");
    {
        // 1) 分配次数**不得随嵌套深度增长**（原先每层 +4 次，是最大的浪费源）
        long long base = 0;
        bool    ok = true;
        int     depth = 0;
        const char* chain[] = {
            "A:CLOSE;",
            "A:MA(CLOSE,5);",
            "A:MA(MA(CLOSE,5),5);",
            "A:MA(MA(MA(CLOSE,5),5),5);",
            "A:MA(MA(MA(MA(CLOSE,5),5),5),5);",
        };
        for (const char* src : chain) {
            const Stat st = Run(f, src);
            std::printf("  深度 %d 分配 %4lld 次\n", depth, st.allocs);
            if (depth == 0) base = st.allocs;
            else if (st.allocs > base) { ok = false; }
            ++depth;
        }
        std::printf("  [%s] 分配次数不随嵌套深度增长\n", ok ? "OK  " : "FAIL");

        // 2) 语句级固定开销（单语句公式的分配次数）应很低
        const Stat simple = Run(f, "A:MA(CLOSE,5);");
        std::printf("  单语句 MA 分配 %lld 次（字节 %lld）\n", simple.allocs, simple.bytes);
        const bool ok2 = simple.allocs <= 12;
        std::printf("  [%s] 单语句分配次数 <= 12\n", ok2 ? "OK  " : "FAIL");

        // 3) 分配字节不应随 n 线性暴涨（说明没有重复的整列拷贝）
        //    n=100 → 2000 根，字节应约 20 倍（正比于 n）而不是 20 倍以上
        const Stat small = Run(MakeFrame(100), "A:MA(CLOSE,5);");
        const Stat big   = Run(MakeFrame(2000), "A:MA(CLOSE,5);");
        const double ratio = (double)big.bytes / (double)(small.bytes ? small.bytes : 1);
        std::printf("  n=100 字节 %lld → n=2000 字节 %lld（比值 %.1f，理论 20）\n",
                    small.bytes, big.bytes, ratio);
        const bool ok3 = ratio < 30.0;
        std::printf("  [%s] 字节增长与 n 成正比（比值 < 30）\n", ok3 ? "OK  " : "FAIL");

        g_pass += (ok ? 1 : 0) + (ok2 ? 1 : 0) + (ok3 ? 1 : 0);
        g_fail += (ok ? 0 : 1) + (ok2 ? 0 : 1) + (ok3 ? 0 : 1);
    }

    // ---- 每次分配的大小明细（区分长 buffer 与小对象）----
    std::printf("\n=== 每次分配的大小明细（A:MA(CLOSE,5)，n=%d）===\n", N);
    {
        const Stat st = Run(f, "A:MA(CLOSE,5);");
        std::printf("  总 %lld 次，共 %lld 字节（平均 %lld B/次）\n",
                    st.allocs, st.bytes, st.bytes / (st.allocs ? st.allocs : 1));
        int idx = 0;
        for (int i = 0; i < st.size_count; ++i) {
            ++idx;
            const size_t sz = st.sizes[i];
            const char* kind = "小对象";
            if      (sz >= 4000) kind = "长 buffer（整列 float）";
            else if (sz >= 512)  kind = "中等（几百字节）";
            std::printf("    #%d  %6zu 字节  %s\n", idx, sz, kind);
        }
        // 分类统计
        long long big = 0, mid = 0, small = 0;
        long long big_bytes = 0;
        for (int i = 0; i < st.size_count; ++i) {
            const size_t sz = st.sizes[i];
            if      (sz >= 4000) { ++big; big_bytes += (long long)sz; }
            else if (sz >= 512)  { ++mid; }
            else                  { ++small; }
        }
        std::printf("  分类：长 buffer %lld 次（%lld 字节） / 中等 %lld 次 / 小对象 %lld 次\n",
                    big, big_bytes, mid, small);
    }

    // ---- 分配来源分解：单独测 EvalVariable / 常量 ----
    std::printf("\n=== 分配来源分解 ===\n");
    {
        // A:CLOSE;  → 1 次变量拷贝 + 1 次 out
        // A:1;      → out.assign
        Stat c1 = Run(f, "A:1;");
        Stat c2 = Run(f, "A:CLOSE;");
        Stat c3 = Run(f, "A:MA(CLOSE,5);");
        std::printf("  常量输出      : %lld 次分配\n", c1.allocs);
        std::printf("  单变量        : %lld 次分配（比常量多 %lld 次 = 变量拷贝）\n",
                    c2.allocs, c2.allocs - c1.allocs);
        std::printf("  MA(CLOSE,5)   : %lld 次分配（比单变量多 %lld 次 = MA 的中间序列 + 结果）\n",
                    c3.allocs, c3.allocs - c2.allocs);
    }

    // ---- 节点数 vs 分配数：验证是否线性 ----
    std::printf("\n=== 嵌套深度 vs 分配次数（验证是否随节点数线性增长）===\n");
    {
        const char* chain[] = {
            "A:CLOSE;",
            "A:MA(CLOSE,5);",
            "A:MA(MA(CLOSE,5),5);",
            "A:MA(MA(MA(CLOSE,5),5),5);",
            "A:MA(MA(MA(MA(CLOSE,5),5),5),5);",
        };
        int depth = 0;
        for (const char* s : chain) {
            const Stat st = Run(f, s);
            std::printf("  深度 %d: %-40s 分配 %4lld 次  字节 %8lld  耗时 %7.2f us\n",
                        depth++, s, st.allocs, st.bytes, st.us);
        }
    }

    // ---- 优化机会量化：n 越大，拷贝浪费越明显 ----
    std::printf("\n=== 拷贝浪费随 n 增长（每根 4 字节）===\n");
    {
        for (int n : {100, 500, 2000, 10000}) {
            const Frame fn = MakeFrame(n);
            const Stat st = Run(fn, "A:CLOSE;");
            std::printf("  n=%-6d 分配 %4lld 次  字节 %9lld  耗时 %8.2f us\n",
                        n, st.allocs, st.bytes, st.us);
        }
    }

    std::printf("\n========================================\n");
    std::printf("效率断言：通过 %d, 失败 %d\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
