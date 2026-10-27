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
