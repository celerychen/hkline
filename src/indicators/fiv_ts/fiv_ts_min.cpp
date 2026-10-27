#include "fiv_ts_min.h"
#include "fiv_ts_extreme_detail.hpp"

// 扩展版（默认）：预热段取"已有数据"的最小值，不输出 NaN。
std::vector<float> fiv_ts_min(const std::vector<float>& x, int window) {
    return fivts_detail::rolling_extreme<false, true>(x, window);
}

// 严格版：预热段为 NaN（等价 pandas rolling(w).min()）。
std::vector<float> fiv_ts_min_strict(const std::vector<float>& x, int window) {
    return fivts_detail::rolling_extreme<false, false>(x, window);
}
