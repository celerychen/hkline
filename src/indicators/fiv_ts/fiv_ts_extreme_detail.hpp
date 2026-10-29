#pragma once
#include <cmath>
#include <vector>

// 内部实现（不对外）：分块前后缀（van Herk / Gil-Werman）求滑动窗口极值。
// fiv_ts_max / fiv_ts_min 共用这一份代码，避免两处重复实现。
//
// kExpanding = true ：预热段（不足 window 根）取"已有数据"的极值，不输出 NaN。
// kExpanding = false：预热段输出 NaN（等价 pandas rolling(w).max() 的 min_periods=w）。
// 两者在 i >= window-1 上完全一致。
namespace fivts_detail {

template <bool kMax, bool kExpanding>
inline std::vector<float> rolling_extreme(const std::vector<float>& x, int window) {
    const size_t n = x.size();
    std::vector<float> out(n, (float)NAN);
    if (window <= 0 || n == 0) return out;
    const size_t p = (size_t)window;

    if (kExpanding) {
        // 预热段：前缀极值（窗口还没撑满，用 [0..i]）
        const size_t warm = (p - 1 < n) ? p - 1 : n;
        float m = x[0];
        out[0] = m;
        for (size_t i = 1; i < warm; ++i) {
            if (kMax ? (x[i] > m) : (x[i] < m)) m = x[i];
            out[i] = m;
        }
    }
    if (n < p) return out;

    // 正向：块内前缀极值
    std::vector<float> pre(n);
    for (size_t b = 0; b < n; b += p) {
        const size_t e = (b + p < n) ? b + p : n;
        float m = x[b];
        pre[b] = m;
        for (size_t i = b + 1; i < e; ++i) {
            if (kMax ? (x[i] > m) : (x[i] < m)) m = x[i];
            pre[i] = m;
        }
    }
    // 反向：块内后缀极值，同时出结果（窗口 [i, i+p-1] 的极值 = op(suf[i], pre[i+p-1])）
    for (size_t b = 0; b < n; b += p) {
        const size_t e = (b + p < n) ? b + p : n;
        float m = x[e - 1];
        for (size_t i = e; i-- > b; ) {
            if (kMax ? (x[i] > m) : (x[i] < m)) m = x[i];
            const size_t w = i + p - 1;
            if (w < n) {
                const float q = pre[w];
                out[w] = kMax ? (m > q ? m : q) : (m < q ? m : q);
            }
        }
    }
    return out;
}

}  // namespace fivts_detail

// ────────────────────────────────────────────────────────────
// 就地写入变体：直接写进调用方缓冲，不分配新 vector
// ────────────────────────────────────────────────────────────
// 用途：DSL 求值器每层嵌套调用一次窗口算子，返回 vector 的版本会
// 造成「分配 8KB + 拷贝 8KB」的纯浪费。数值口径与对应版本完全一致。
//
// 注意：out 需已按 n resize；x 与 out 不得重叠。
template <bool kMax, bool kExpanding>
inline void rolling_extreme_into(const std::vector<float>& x, int window,
                                 std::vector<float>& out,
                                 std::vector<float>& scratch) {
    const size_t n = x.size();
    out.resize(n);
    for (size_t i = 0; i < n; ++i) out[i] = (float)NAN;
    if (window <= 0 || n == 0) return;
    const size_t p = (size_t)window;

    if (kExpanding) {
        const size_t warm = (p - 1 < n) ? p - 1 : n;
        float m = x[0];
        out[0] = m;
        for (size_t i = 1; i < warm; ++i) {
            if (kMax ? (x[i] > m) : (x[i] < m)) m = x[i];
            out[i] = m;
        }
    }
    if (n < p) return;

    // pre 数组用调用方的 scratch（避免每次调用分配一个 n 元素的 vector）
    scratch.resize(n);
    float* pre = scratch.data();
    for (size_t b = 0; b < n; b += p) {
        const size_t e = (b + p < n) ? b + p : n;
        float m = x[b];
        pre[b] = m;
        for (size_t i = b + 1; i < e; ++i) {
            if (kMax ? (x[i] > m) : (x[i] < m)) m = x[i];
            pre[i] = m;
        }
    }
    for (size_t b = 0; b < n; b += p) {
        const size_t e = (b + p < n) ? b + p : n;
        float m = x[e - 1];
        for (size_t i = e; i-- > b; ) {
            if (kMax ? (x[i] > m) : (x[i] < m)) m = x[i];
            const size_t w = i + p - 1;
            if (w < n) {
                const float q = pre[w];
                out[w] = kMax ? (m > q ? m : q) : (m < q ? m : q);
            }
        }
    }
}

inline void fiv_ts_max_into(const std::vector<float>& x, int window, std::vector<float>& out,
                            std::vector<float>& scratch) {
    rolling_extreme_into<true, true>(x, window, out, scratch);
}
inline void fiv_ts_max_strict_into(const std::vector<float>& x, int window, std::vector<float>& out,
                                   std::vector<float>& scratch) {
    rolling_extreme_into<true, false>(x, window, out, scratch);
}
inline void fiv_ts_min_into(const std::vector<float>& x, int window, std::vector<float>& out,
                            std::vector<float>& scratch) {
    rolling_extreme_into<false, true>(x, window, out, scratch);
}
inline void fiv_ts_min_strict_into(const std::vector<float>& x, int window, std::vector<float>& out,
                                   std::vector<float>& scratch) {
    rolling_extreme_into<false, false>(x, window, out, scratch);
}
