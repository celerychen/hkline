#include "fiv_ts_max.h"
#include "fiv_ts_extreme_detail.hpp"

// 扩展版（默认）：预热段取"已有数据"的最大值，不输出 NaN。
std::vector<float> fiv_ts_max(const std::vector<float>& x, int window) {
    return fivts_detail::rolling_extreme<true, true>(x, window);
}

// 严格版：预热段为 NaN（等价 pandas rolling(w).max()）。
std::vector<float> fiv_ts_max_strict(const std::vector<float>& x, int window) {
    return fivts_detail::rolling_extreme<true, false>(x, window);
}
