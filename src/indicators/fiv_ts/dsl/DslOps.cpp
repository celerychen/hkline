#include "DslOps.h"

#include <algorithm>

namespace fivts_dsl {

// ============================================================
// WindowSum
// ============================================================
void WindowSum::Reset(int window) {
    window_ = window > 0 ? window : 1;
    count_ = 0;
    seen_ = 0;
    invalid_ = 0;
    sum_ = 0.f;
    buf_.assign((size_t)window_, Nan());
    ok_.assign((size_t)window_, 0);
    head_ = 0;
}

void WindowSum::Push(float x) {
    if (seen_ >= window_) {                       // 缓冲已满，淘汰最老的
        if (ok_[(size_t)head_]) { sum_ -= buf_[(size_t)head_]; --count_; }
        else { --invalid_; }
    }
    buf_[(size_t)head_] = x;
    ok_[(size_t)head_]  = IsValid(x) ? 1 : 0;
    if (IsValid(x)) { sum_ += x; ++count_; }
    else { ++invalid_; }
    head_ = (head_ + 1) % window_;
    ++seen_;
}

// ============================================================
// WindowSumSq
// ============================================================
void WindowSumSq::Reset(int window) {
    window_ = window > 0 ? window : 1;
    count_ = 0;
    seen_ = 0;
    invalid_ = 0;
    sum_ = 0.f;
    sum_sq_ = 0.f;
    buf_.assign((size_t)window_, Nan());
    ok_.assign((size_t)window_, 0);
    head_ = 0;
}

void WindowSumSq::Push(float x) {
    if (seen_ >= window_) {
        if (ok_[(size_t)head_]) {
            const float old = buf_[(size_t)head_];
            sum_ -= old;
            sum_sq_ -= old * old;
            --count_;
        } else {
            --invalid_;
        }
    }
    buf_[(size_t)head_] = x;
    ok_[(size_t)head_]  = IsValid(x) ? 1 : 0;
    if (IsValid(x)) { sum_ += x; sum_sq_ += x * x; ++count_; }
    else { ++invalid_; }
    head_ = (head_ + 1) % window_;
    ++seen_;
}

// ============================================================
// WindowExtreme（单调队列）
// ============================================================
void WindowExtreme::Reset(int window, bool want_max) {
    window_ = window > 0 ? window : 1;
    want_max_ = want_max;
    count_ = 0;
    head_ = 0;
    cap_ = window_ + 1;
    idx_.assign((size_t)cap_, 0);
    val_.assign((size_t)cap_, Nan());
}

float WindowExtreme::Push(float x, int i) {
    if (!IsValid(x)) {
        // 遇 NaN：清空队列（与 formula::HHV/LLV 一致）→ 队空时输出 NaN
        count_ = 0;
        head_ = 0;
        return Nan();
    }
    // 淘汰队尾不优的元素（求最大：队尾值 <= x 则淘汰）
    while (count_ > 0) {
        const int tail = (head_ + count_ - 1) % cap_;
        const float tv = val_[(size_t)tail];
        const bool worse = want_max_ ? (tv <= x) : (tv >= x);
        if (!worse) break;
        --count_;
    }
    const int slot = (head_ + count_) % cap_;
    idx_[(size_t)slot] = i;
    val_[(size_t)slot] = x;
    ++count_;

    // 淘汰超出窗口的队首（绝对下标 <= i - window_）
    while (count_ > 0 && idx_[(size_t)head_] <= i - window_) {
        head_ = (head_ + 1) % cap_;
        --count_;
    }
    if (count_ == 0) return Nan();
    return val_[(size_t)head_];
}

// ============================================================
// 窗口算子实现
// ============================================================

// 窗口预热语义（与 formula 对齐，cross-check 已验证）：
//   MA   → 预热为扩展均值（fiv_ts::sma 口径，**刻意与 formula 不同**，见规范 §2.3）
//   SUM  → 部分窗口也输出（i 从 0 起就有值）
//   其余 → 前 N-1 根输出 NaN（窗口未满不给出结果）

// MA(X,N)：窗口均值，预热为扩展均值（与 fiv_ts::sma 一致）
// NaN 策略：**窗口内含任何 NaN → 该点输出 NaN**（与 formula::MA 一致）。
// 理由：fiv_ts 面板假定输入无 NaN（sma 不做检查，NaN 会污染整条序列），
// 而 DSL 可能拿到含 NaN 的中间结果，此时"跳过 NaN 继续算"会给出用户
// 无法预期的数值。窗口污染 → 输出 NaN，语义最可预测，也便于与 oracle 交叉验证。
void OpsMa(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    WindowSum acc;
    acc.Reset(window);
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        acc.Push(x);
        if (acc.HasInvalid()) continue;             // 窗口内含 NaN → NaN
        if (acc.Count() > 0) out[i] = acc.Mean();   // 扩展均值（预热段也有值）
    }
}

// EMA(X,N)：alpha = 2/(N+1)，第 0 根 = X[0]（与 fiv_ts::ema 一致）
void OpsEma(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    const float alpha = 2.f / (float)(window + 1);
    float prev = Nan();
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        if (!IsValid(x)) { prev = Nan(); continue; }
        prev = IsValid(prev) ? x * alpha + prev * (1.f - alpha) : x;
        out[i] = prev;
    }
}

// SMA(X,N,M)：递归平滑 Y = (M*X + (N-M)*Y') / N
// 等价写法：alpha = M/N，Y = alpha*X + (1-alpha)*Y'
void OpsSma(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 3 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    const float weight = FloatArg(ctx, args, 2, 1.f);
    if (window <= 0 || weight <= 0.f) return;

    const float alpha = weight / (float)window;
    float prev = Nan();
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        if (!IsValid(x)) { prev = Nan(); continue; }
        prev = IsValid(prev) ? alpha * x + (1.f - alpha) * prev : x;
        out[i] = prev;
    }
}

// SUM(X,N)：窗口求和；N<=0 时从首根累计
// 预热：部分窗口也输出（i 从 0 起就有值，与 formula::SUM 一致）
// NaN 策略（与 formula::SUM 严格一致）：
//   · 当前点为 NaN        → 该点输出 NaN，但累加器 s **不清零**（继续用）
//   · 移出窗口的旧值是 NaN → **不减**（NaN 在 s 里当"占位但不计值"）
//   · N<=0 时遇 NaN       → s 归零重来（后续点也输出 NaN）
// 这一点与 MA/STD 的"窗口含 NaN → 整点 NaN"不同：SUM 的语义是
// "有效值之和"，NaN 只是不计入和、不影响其它点。
void OpsSum(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 0);
    if (window <= 0) {
        float acc = 0.f;
        bool broken = false;
        for (int i = 0; i < n; ++i) {
            const float x = ctx.At(args[0], i);
            if (!IsValid(x)) { broken = true; acc = 0.f; out[i] = Nan(); continue; }
            if (broken) { out[i] = Nan(); continue; }
            acc += x;
            out[i] = acc;
        }
        return;
    }

    // 窗口内有效值之和（NaN 不计入和，但也不清零）
    WindowSum acc;
    acc.Reset(window);
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        acc.Push(x);
        if (!IsValid(x)) { out[i] = Nan(); continue; }   // 当前点 NaN → 输出 NaN
        out[i] = acc.Sum();                              // 部分窗口也输出
    }
}

// HHV(X,N)：窗口最高值（单调队列 O(N)）
// 预热：前 N-1 根输出 NaN（窗口未满不给结果，与 formula::HHV 一致）
// NaN：遇 NaN 清空队列 → 队空时输出 NaN
void OpsHhv(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    WindowExtreme ext;
    ext.Reset(window, true);
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        const float v = ext.Push(x, i);
        if (i >= window - 1) out[i] = v;             // 窗口未满 → NaN
    }
}

// LLV(X,N)：窗口最低值（单调队列 O(N)）
void OpsLlv(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    WindowExtreme ext;
    ext.Reset(window, false);
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        const float v = ext.Push(x, i);
        if (i >= window - 1) out[i] = v;
    }
}

// STD(X,N)：窗口样本标准差（ddof=1，与 fiv_ts_boll 的 rolling_std(p,1) 一致）
// 预热：前 N-1 根 NaN；NaN：窗口内含 NaN → NaN
//
// **必须用两遍算法**（先求窗口均值，再求离差平方和），不能用
// 单遍的 E[X²]-E[X]²：后者在大均值小波动时会灾难性抵消
// （实测本票数据下单遍偏差达 0.013，而正确值应在 1e-6 量级）。
void OpsStd(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    std::vector<float> buf((size_t)window, Nan());
    std::vector<char>  ok((size_t)window, 0);
    int head = 0;
    int seen = 0;

    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        buf[(size_t)head] = x;
        ok[(size_t)head]  = IsValid(x) ? 1 : 0;
        head = (head + 1) % window;
        ++seen;
        if (seen < window) continue;                 // 窗口未满 → NaN

        // 第一遍：窗口均值（遇无效值 → 整点 NaN）
        float sum = 0.f;
        int   cnt = 0;
        bool  broken = false;
        for (int k = 0; k < window; ++k) {
            const int slot = (head + k) % window;    // head 指向最老
            if (!ok[(size_t)slot]) { broken = true; break; }
            sum += buf[(size_t)slot];
            ++cnt;
        }
        if (broken || cnt < 2) continue;             // 含 NaN 或样本不足 → NaN

        // 第二遍：离差平方和
        const float mean = sum / (float)cnt;
        float sq = 0.f;
        for (int k = 0; k < window; ++k) {
            const int slot = (head + k) % window;
            const float d = buf[(size_t)slot] - mean;
            sq += d * d;
        }
        out[i] = std::sqrt(sq / (float)(cnt - 1));    // ddof=1（样本口径）
    }
}

// DEVSQ(X,N)：窗口离差平方和
void OpsDevsq(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    WindowSumSq acc;
    acc.Reset(window);
    for (int i = 0; i < n; ++i) {
        acc.Push(ctx.At(args[0], i));
        if (i < window - 1) continue;
        if (acc.HasInvalid()) continue;
        const int cnt = acc.Count();
        if (cnt < 1) continue;
        const float mean = acc.Sum() / (float)cnt;
        out[i] = acc.SumSq() - mean * mean * (float)cnt;
    }
}

// AVEDEV(X,N)：窗口平均绝对偏差
void OpsAvedev(const DslCtx& ctx, const Arg* args, int argc, float* out, int n) {
    FillNan(out, n);
    if (argc < 2 || n <= 0) return;
    const int window = IntArg(ctx, args, 1, 1);
    if (window <= 0) return;

    std::vector<float> buf((size_t)window, Nan());
    std::vector<char>  ok((size_t)window, 0);
    int head = 0;
    int seen = 0;
    for (int i = 0; i < n; ++i) {
        const float x = ctx.At(args[0], i);
        buf[(size_t)head] = x;
        ok[(size_t)head]  = IsValid(x) ? 1 : 0;
        head = (head + 1) % window;
        ++seen;
        if (seen < window) continue;              // 窗口未满 → NaN

        // 统计窗口内的均值与偏差和（两遍）
        float sum = 0.f;
        int   cnt = 0;
        for (int k = 0; k < window; ++k) {
            const int slot = (head + k) % window;   // head 指向最老
            if (!ok[(size_t)slot]) continue;
            sum += buf[(size_t)slot];
            ++cnt;
        }
        if (cnt < 1) continue;
        const float mean = sum / (float)cnt;
        float dev = 0.f;
        for (int k = 0; k < window; ++k) {
            const int slot = (head + k) % window;
            if (!ok[(size_t)slot]) continue;
            dev += std::fabs(buf[(size_t)slot] - mean);
        }
        out[i] = dev / (float)cnt;
    }
}

}  // namespace fivts_dsl
