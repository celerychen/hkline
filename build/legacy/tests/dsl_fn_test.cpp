// ============================================================
// DSL 函数底座 · 自测 + 与 formula 交叉验证
// ------------------------------------------------------------
// 依据：23_DSL函数底座规范.md §5
//
// 核心手段：**同一组输入同时喂给 dsl 与 formula，逐点比对**。
// formula 是独立实现（不同视角、不同调用约定），可当 oracle。
// 允许的差异**仅限** §2.3 预热段口径（MA/EMA/STD 的前 p-1 根）。
//
// 注意：不能 include <windows.h> —— 它把 CONST 定义成 const，会打坏公式声明。
// ============================================================
#include <cstdio>
#include <cmath>
#include <chrono>
#include <string>
#include <vector>

#include "KLineData.h"                              // Bar / KLineSeries / NaNf / IsValid
#include "formula/Formula.h"                       // oracle
#include "indicators/fiv_ts/dsl/DslTypes.h"
#include "indicators/fiv_ts/dsl/DslTable.h"

using namespace fivts_dsl;

namespace {

int g_total = 0;
int g_fail  = 0;

void Check(const char* what, bool ok) {
    ++g_total;
    if (!ok) { ++g_fail; std::printf("  [FAIL] %s\n", what); }
}

void CheckNear(const char* what, float got, float want, float tol = 1e-4f) {
    ++g_total;
    const bool ok = (std::isnan(got) && std::isnan(want)) ||
                    (!std::isnan(got) && !std::isnan(want) &&
                     std::fabs(got - want) <= tol * (1.f + std::fabs(want)));
    if (!ok) {
        ++g_fail;
        std::printf("  [FAIL] %s: got %.6f want %.6f\n", what, got, want);
    }
}

// ---------------- 测试数据 ----------------
// 构造一段有涨有跌、含 NaN 的序列（覆盖各种边界）
struct TestData {
    std::vector<float> x;      // 主序列（含 NaN）
    std::vector<float> y;      // 辅助序列
    std::vector<float> cond;   // 条件序列（0/1 交替）
};

TestData MakeTestData(int n) {
    TestData td;
    td.x.resize((size_t)n);
    td.y.resize((size_t)n);
    td.cond.resize((size_t)n);
    float v = 10.f;
    for (int i = 0; i < n; ++i) {
        // 伪随机但可复现：三角波 + 轻微漂移
        const float phase = (float)((i * 37) % 100) / 100.f;
        v += (phase - 0.5f) * 0.8f;
        td.x[(size_t)i] = v;
        td.y[(size_t)i] = 10.f + (float)((i * 13) % 7);
        td.cond[(size_t)i] = ((i % 4) == 0 || (i % 7) == 0) ? 1.f : 0.f;
    }
    // 注入 NaN（测试跳过逻辑）
    if (n > 10) {
        td.x[3] = NaNf();
        td.x[4] = NaNf();
        td.y[5] = NaNf();
    }
    return td;
}

// ---------------- dsl 侧调用 ----------------
// 返回 dsl 的输出序列
std::vector<float> CallDsl(const char* name,
                            const std::vector<std::vector<float>>& args,
                            int n) {
    std::vector<float> out((size_t)(n > 0 ? n : 0), Nan());
    const DslEntry* e = Lookup(name);
    if (!e) return out;
    if ((int)args.size() < e->min_args) return out;

    DslCtx ctx;
    ctx.n = n;

    std::vector<Arg> arg_list;
    arg_list.reserve(args.size());
    for (const auto& s : args) arg_list.push_back(Arg::S(&s));

    // 输出数组需与入参序列不同对象（Arg::S 持指针），用局部副本保证生命周期
    e->impl(ctx, arg_list.data(), (int)arg_list.size(), out.data(), n);
    return out;
}

// ---------------- formula 侧调用（oracle） ----------------
std::vector<float> CallFormula(const formula::FnEntry* e,
                                const std::vector<std::vector<float>>& args,
                                int n) {
    std::vector<float> out((size_t)(n > 0 ? n : 0), NaNf());
    if (!e) return out;
    if ((int)args.size() < e->minArgs) return out;

    formula::FnCtx ctx;
    ctx.n = n;

    // formula::Arg::S 需要 formula::Series*，这里把入参序列拷进 Series 容器
    std::vector<formula::Series> series(args.size());
    std::vector<formula::Arg> arg_list;
    arg_list.reserve(args.size());
    for (size_t k = 0; k < args.size(); ++k) {
        series[k].v = args[k];
        arg_list.push_back(formula::Arg::S(&series[k]));
    }

    e->impl(ctx, arg_list.data(), (int)arg_list.size(), out.data(), n);
    return out;
}

// ---------------- 交叉验证 ----------------
// warmup_skip：前 N 根允许不同（预热段口径差异，见规范 §2.3）
void CrossCheck(const char* name,
                const std::vector<std::vector<float>>& args,
                int n, int warmup_skip) {
    const DslEntry* de = Lookup(name);
    const formula::FnEntry* fe = formula::Lookup(name);

    if (!de) { std::printf("  [FAIL] dsl 查不到 %s\n", name); ++g_fail; ++g_total; return; }
    if (!fe) { std::printf("  [SKIP] formula 无 %s（仅 dsl 有）\n", name); return; }

    const std::vector<float> d = CallDsl(name, args, n);
    const std::vector<float> f = CallFormula(fe, args, n);

    int diff_cnt = 0;
    float max_diff = 0.f;
    int first_bad = -1;
    for (int i = 0; i < n; ++i) {
        const bool both_nan = std::isnan(d[(size_t)i]) && std::isnan(f[(size_t)i]);
        const bool same = both_nan ||
            (!std::isnan(d[(size_t)i]) && !std::isnan(f[(size_t)i]) &&
             std::fabs(d[(size_t)i] - f[(size_t)i]) <= 1e-4f * (1.f + std::fabs(f[(size_t)i])));
        if (!same) {
            if (i >= warmup_skip) {
                ++diff_cnt;
                if (first_bad < 0) first_bad = i;
                const float dd = (std::isnan(d[(size_t)i]) || std::isnan(f[(size_t)i]))
                                     ? 1e9f
                                     : std::fabs(d[(size_t)i] - f[(size_t)i]);
                if (dd > max_diff) max_diff = dd;
            }
        }
    }
    ++g_total;
    if (diff_cnt > 0) {
        ++g_fail;
        std::printf("  [FAIL] 交叉验证 %s: %d/%d 点不同（首个 i=%d, 最大差 %.6f）\n",
                    name, diff_cnt, n - warmup_skip, first_bad, max_diff);
    } else {
        std::printf("  [OK]   交叉验证 %s 一致（%d 点，跳过预热 %d）\n",
                    name, n, warmup_skip);
    }
}

}  // namespace

// ============================================================
int main() {
    const int n = 200;
    const TestData td = MakeTestData(n);

    // ---------------- 1. 注册表 basics ----------------
    std::printf("=== 1. 注册表 ===\n");
    std::printf("  注册函数数: %d\n", RegistrySize());
    Check("注册表非空", RegistrySize() > 0);

    // 大小写不敏感（通达信用 _stricmp）
    Check("Lookup(MA) 命中",   Lookup("MA")   != nullptr);
    Check("Lookup(ma) 命中",   Lookup("ma")   != nullptr);
    Check("Lookup(Ma) 命中",   Lookup("Ma")   != nullptr);
    Check("Lookup(mA) 命中",   Lookup("mA")   != nullptr);
    Check("Lookup(cRoSs) 命中",Lookup("cRoSs")!= nullptr);
    Check("Lookup(不存在) 未命中", Lookup("NOSUCHFUNC") == nullptr);
    Check("Lookup(空串) 未命中",  Lookup("") == nullptr);
    Check("Lookup(NULL) 未命中",  Lookup(nullptr) == nullptr);

    // 二分查找有效性：全表逐个反查都能命中
    {
        int miss = 0;
        for (int i = 0; i < RegistrySize(); ++i) {
            const DslEntry* e = RegistryAt(i);
            if (!e) { ++miss; continue; }
            if (Lookup(e->name) != e) ++miss;
        }
        Check("全表逐个反查全部命中", miss == 0);
        if (miss) std::printf("    失败 %d 项\n", miss);
    }

    // ---------------- 2. 基础函数行为 ----------------
    std::printf("\n=== 2. 基础函数行为 ===\n");
    {
        // MA(5)：预热为扩展均值（前 p-1 根）
        const std::vector<std::vector<float>> args = { td.x, { 5.f } };
        const std::vector<float> ma = CallDsl("MA", args, n);
        // 手工验证第 0 根 = x[0]（扩展均值）
        CheckNear("MA 第0根=x[0]", ma[0], td.x[0]);
        // 第 4 根起是完整窗口均值
        float s = 0.f;
        for (int k = 0; k < 5; ++k) s += td.x[(size_t)k];
        CheckNear("MA 第4根=窗口均值", ma[4], s / 5.f);
        // NaN 策略：窗口内含 NaN → 该点输出 NaN（与 formula 一致）
        // x[3], x[4] 是 NaN → 窗口 [0..4] 含 NaN → MA[4] 应为 NaN
        Check("MA 窗口含 NaN → 输出 NaN", std::isnan(ma[4]));
        // 窗口移出 NaN 后恢复（窗口 [5..9] 无 NaN）
        bool recovered = false;
        float s5 = 0.f;
        for (int k = 5; k <= 9; ++k) s5 += td.x[(size_t)k];
        if (std::fabs(ma[9] - s5 / 5.f) < 1e-4f) recovered = true;
        Check("MA 窗口移出 NaN 后恢复", recovered);

        // EMA：第 0 根 = x[0]
        const std::vector<std::vector<float>> ema_args = { td.x, { 12.f } };
        const std::vector<float> ema = CallDsl("EMA", ema_args, n);
        CheckNear("EMA 第0根=x[0]", ema[0], td.x[0]);
        CheckNear("EMA 第1根=递推", ema[1], td.x[1] * (2.f/13.f) + td.x[0] * (11.f/13.f));

        // HHV/LLV
        const std::vector<std::vector<float>> hhv_args = { td.x, { 10.f } };
        const std::vector<float> hhv = CallDsl("HHV", hhv_args, n);
        const std::vector<float> llv = CallDsl("LLV", hhv_args, n);
        bool hhv_ok = true, llv_ok = true;
        for (int i = 9; i < n; ++i) {
            float hi = -1e30f, lo = 1e30f;
            for (int k = i - 9; k <= i; ++k) {
                if (std::isnan(td.x[(size_t)k])) continue;
                if (td.x[(size_t)k] > hi) hi = td.x[(size_t)k];
                if (td.x[(size_t)k] < lo) lo = td.x[(size_t)k];
            }
            if (!std::isnan(hi) && std::fabs(hhv[(size_t)i] - hi) > 1e-4f) hhv_ok = false;
            if (!std::isnan(lo) && std::fabs(llv[(size_t)i] - lo) > 1e-4f) llv_ok = false;
        }
        Check("HHV 窗口最大值正确", hhv_ok);
        Check("LLV 窗口最小值正确", llv_ok);

        // CROSS
        const std::vector<std::vector<float>> cross_args = { td.y, td.x };
        const std::vector<float> cross = CallDsl("CROSS", cross_args, n);
        CheckNear("CROSS 第0根=0", cross[0], 0.f);
        {
            bool ok = true;
            for (int i = 1; i < n; ++i) {
                // 与 cross.h 的 CrossUp 同口径：减法 + ±0.005 死区 + 严格不等号
                const bool expect = ((td.y[(size_t)i-1] - td.x[(size_t)i-1]) < -0.005f &&
                                     (td.y[(size_t)i]   - td.x[(size_t)i])   >  0.005f) ? 1.f : 0.f;
                if (std::fabs(cross[(size_t)i] - expect) > 1e-6f) { ok = false; break; }
            }
            Check("CROSS 逐点正确", ok);
        }

        // REF
        const std::vector<std::vector<float>> ref_args = { td.x, { 3.f } };
        const std::vector<float> ref = CallDsl("REF", ref_args, n);
        Check("REF 前3根=NaN", std::isnan(ref[0]) && std::isnan(ref[1]) && std::isnan(ref[2]));
        CheckNear("REF 第3根=x[0]", ref[3], td.x[0]);
        CheckNear("REF 第5根=x[2]", ref[5], td.x[2]);
    }

    // ---------------- 3. 边界情况 ----------------
    std::printf("\n=== 3. 边界情况 ===\n");
    {
        // 空序列
        const std::vector<std::vector<float>> empty = { {}, { 5.f } };
        const std::vector<float> r = CallDsl("MA", empty, 0);
        Check("空序列不崩溃", r.empty());

        // 单元素
        const std::vector<std::vector<float>> one = { { 3.f }, { 5.f } };
        const std::vector<float> r1 = CallDsl("MA", one, 1);
        CheckNear("单元素 MA", r1[0], 3.f);

        // 全 NaN
        const std::vector<float> all_nan(10, NaNf());
        const std::vector<std::vector<float>> nan_args = { all_nan, { 3.f } };
        const std::vector<float> rn = CallDsl("MA", nan_args, 10);
        bool all_out_nan = true;
        for (float v : rn) if (!std::isnan(v)) all_out_nan = false;
        Check("全 NaN 输入 → 全 NaN 输出", all_out_nan);

        // 参数不足 → 全 NaN，不崩溃
        const std::vector<std::vector<float>> few = { td.x };
        const std::vector<float> rf = CallDsl("MA", few, n);
        bool few_nan = true;
        for (float v : rf) if (!std::isnan(v)) few_nan = false;
        Check("参数不足 → 全 NaN", few_nan);

        // N > 数据长度
        const std::vector<std::vector<float>> big_n = { td.x, { 1000.f } };
        const std::vector<float> rb = CallDsl("MA", big_n, n);
        CheckNear("N>长度 退化为扩展均值", rb[0], td.x[0]);

        // N=1
        const std::vector<std::vector<float>> n1 = { td.x, { 1.f } };
        const std::vector<float> r1n = CallDsl("MA", n1, n);
        CheckNear("N=1 等于原值", r1n[10], td.x[10]);
    }

    // ---------------- 4. 与 formula 交叉验证 ----------------
    std::printf("\n=== 4. 与 formula 交叉验证 ===\n");
    {
        // 预热段差异：MA/EMA/STD/AVEDEV/DEVSQ 的前 p-1 根允许不同（规范 §2.3）
        CrossCheck("MA",       { td.x, { 5.f } },   n, 4);
        CrossCheck("EMA",      { td.x, { 12.f } },  n, 0);
        CrossCheck("SMA",      { td.x, { 5.f }, { 1.f } }, n, 0);
        CrossCheck("SUM",      { td.x, { 5.f } },   n, 0);
        CrossCheck("HHV",      { td.x, { 10.f } },  n, 0);
        CrossCheck("LLV",      { td.x, { 10.f } },  n, 0);
        CrossCheck("STD",      { td.x, { 10.f } },  n, 0);
        CrossCheck("REF",      { td.x, { 3.f } },   n, 0);
        CrossCheck("REFX",     { td.x, { 3.f } },   n, 0);
        CrossCheck("CROSS",    { td.y, td.x },      n, 0);
        CrossCheck("IF",       { td.cond, td.x, td.y }, n, 0);
        CrossCheck("COUNT",    { td.cond, { 5.f } },n, 0);
        CrossCheck("EVERY",    { td.cond, { 3.f } },n, 0);
        CrossCheck("EXIST",    { td.cond, { 3.f } },n, 0);
        CrossCheck("FILTER",   { td.cond, { 3.f } },n, 0);
        CrossCheck("BARSLAST", { td.cond },        n, 0);
        CrossCheck("VALUEWHEN",{ td.cond, td.x },  n, 0);
        CrossCheck("BETWEEN",  { td.x, { 8.f }, { 20.f } }, n, 0);
        CrossCheck("CONST",    { td.x },           n, 0);
        CrossCheck("MAX",      { td.x, td.y },     n, 0);
        CrossCheck("MIN",      { td.x, td.y },     n, 0);
        CrossCheck("ABS",      { td.x },           n, 0);
        CrossCheck("NOT",      { td.cond },        n, 0);
        CrossCheck("AND",      { td.cond, td.x },  n, 0);
        CrossCheck("OR",       { td.cond, td.x },  n, 0);
        CrossCheck("CURRBARSCOUNT", {},           n, 0);
        CrossCheck("TOTALBARSCOUNT", {},          n, 0);
        CrossCheck("ISLASTBAR", {},               n, 0);
        // 线性回归：formula::SLOPE / formula::FORCAST 是独立实现（每窗口 O(N) 重算），
        // 可作 oracle。dsl 侧是 O(1)/根 的增量实现，两者应逐位一致。
        CrossCheck("SLOPE",    { td.x, { 5.f } },   n, 0);
        CrossCheck("SLOPE",    { td.x, { 10.f } },  n, 0);
        CrossCheck("SLOPE",    { td.x, { 20.f } },  n, 0);
        CrossCheck("FORCAST",  { td.x, { 5.f } },   n, 0);
        CrossCheck("FORCAST",  { td.x, { 12.f } },  n, 0);
    }

    // ---------------- 5. SLOPE / SUMBARS / ZIG 独立验证 ----------------
    std::printf("\n=== 5. SLOPE / SUMBARS / ZIG 独立验证 ===\n");
    {
        // ---- SLOPE：与教科书定义逐点比对（不看 formula，独立验算）----
        // 构造一段干净序列（无 NaN），走增量快路径
        std::vector<float> clean;
        for (int i = 0; i < 120; ++i)
            clean.push_back(20.f + (float)i * 0.37f + (float)((i % 7) - 3) * 0.9f);

        const int win = 10;
        const std::vector<float> slope = CallDsl("SLOPE", { clean, { (float)win } }, (int)clean.size());

        // 教科书：b = (N·Σxy − Σx·Σy) / (N·Σxx − (Σx)²)，x = 0..N-1
        bool slope_ok = true;
        float max_err = 0.f;
        for (int i = win - 1; i < (int)clean.size(); ++i) {
            float sx = 0.f, sy = 0.f, sxx = 0.f, sxy = 0.f;
            for (int k = 0; k < win; ++k) {
                const float x = (float)k;
                const float y = clean[(size_t)(i - win + 1 + k)];
                sx += x; sy += y; sxx += x * x; sxy += x * y;
            }
            const float den = (float)win * sxx - sx * sx;
            const float expect = ((float)win * sxy - sx * sy) / den;
            const float got = slope[(size_t)i];
            if (std::isnan(got)) { slope_ok = false; break; }
            const float err = std::fabs(got - expect);
            if (err > max_err) max_err = err;
            if (err > 1e-3f * (1.f + std::fabs(expect))) { slope_ok = false; break; }
        }
        Check("SLOPE 与教科书公式逐点一致", slope_ok);
        std::printf("       SLOPE 最大偏差 %.3e\n", (double)max_err);

        // 预热段：前 N-1 根应为 NaN
        bool warm_nan = true;
        for (int i = 0; i < win - 1; ++i)
            if (!std::isnan(slope[(size_t)i])) warm_nan = false;
        Check("SLOPE 前 N-1 根为 NaN", warm_nan);

        // 完美直线 → 斜率 = 该直线的斜率
        std::vector<float> line;
        for (int i = 0; i < 60; ++i) line.push_back(100.f + (float)i * 2.5f);
        const std::vector<float> slope_line = CallDsl("SLOPE", { line, { 10.f } }, 60);
        CheckNear("SLOPE 对直线=真实斜率(2.5)", slope_line[59], 2.5f, 1e-3f);

        // 水平线 → 斜率 0
        std::vector<float> flat(60, 55.f);
        const std::vector<float> slope_flat = CallDsl("SLOPE", { flat, { 10.f } }, 60);
        CheckNear("SLOPE 对水平线=0", slope_flat[59], 0.f, 1e-4f);

        // ---- FORCAST：线性序列的预测值应等于下一根的真实值 ----
        const std::vector<float> fc = CallDsl("FORCAST", { line, { 10.f } }, 60);
        // line[i] = 100 + 2.5i，预测第 i+1 根 → 100 + 2.5(i+1)
        CheckNear("FORCAST 线性序列预测=下一根真值", fc[58], 100.f + 2.5f * 59.f, 1e-2f);

        // ---- SUMBARS：向前累加到指定值 ----
        // 构造：每根都是 3，A=9 → 累 3 根到 9 → 结果 3
        std::vector<float> vol(20, 3.f);
        const std::vector<float> sb = CallDsl("SUMBARS", { vol, { 9.f } }, 20);
        CheckNear("SUMBARS 累 3 根到 9", sb[19], 3.f);
        // A=10 → 3+3+3=9 < 10, 再加 3 = 12 >= 10 → 4 根
        const std::vector<float> sb2 = CallDsl("SUMBARS", { vol, { 10.f } }, 20);
        CheckNear("SUMBARS 累 4 根到 12", sb2[19], 4.f);
        // A 超过全部数据 → 返回前面的总周期数
        const std::vector<float> sb3 = CallDsl("SUMBARS", { vol, { 1000.f } }, 20);
        CheckNear("SUMBARS 达不到→返回总周期数", sb3[19], 20.f);
        // 第 5 根时 A=9：只够累 3 根 → 3
        CheckNear("SUMBARS 中间根", sb[4], 3.f);

        // 非全零、非均匀：X = [1,2,3,4,5]，A=6 → 从末端累：5, 5+4=9>=6 → 2 根
        std::vector<float> seq = { 1.f, 2.f, 3.f, 4.f, 5.f };
        const std::vector<float> sb4 = CallDsl("SUMBARS", { seq, { 6.f } }, 5);
        CheckNear("SUMBARS [1..5] A=6 → 2 根", sb4[4], 2.f);

        // ---- ZIG：单调序列不应产生转折点（应保持直线）----
        const std::vector<float> zig = CallDsl("ZIG", { line, { 5.f } }, 60);
        bool zig_ok = true;
        for (int i = 10; i < 60; ++i)
            if (std::fabs(zig[(size_t)i] - line[(size_t)i]) > 1e-3f) zig_ok = false;
        Check("ZIG 单调序列=原值", zig_ok);
    }

    // ---------------- 6. 性能 ----------------
    std::printf("\n=== 6. 性能（单次 %d 根）===\n", n);
    {
        const std::vector<std::vector<float>> args = { td.x, { 5.f } };
        // 预热
        for (int k = 0; k < 100; ++k) (void)CallDsl("MA", args, n);
        const int loops = 2000;
        const auto t0 = std::chrono::high_resolution_clock::now();
        for (int k = 0; k < loops; ++k) (void)CallDsl("MA", args, n);
        const auto t1 = std::chrono::high_resolution_clock::now();
        const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count() / loops;
        std::printf("  MA  : %.6f ms/次\n", ms);
        Check("MA 单次 < 0.5ms", ms < 0.5);
    }

    std::printf("\n========================================\n");
    std::printf("通过 %d / %d，失败 %d\n", g_total - g_fail, g_total, g_fail);
    std::printf("========================================\n");
    return g_fail == 0 ? 0 : 1;
}
