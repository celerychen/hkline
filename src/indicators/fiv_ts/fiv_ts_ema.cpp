#include "fiv_ts_ema.h"
#include "common.hpp"

// 纯价格类指标：内部全程 float，不升 double。
// common.hpp::ema 已实现 pandas ewm(span=p, adjust=False) 语义，直接复用。
void compute_ema(const std::vector<float>& close,
                 const std::vector<int>& periods,
                 std::vector<std::vector<float>>& out) {
    out.clear();
    out.reserve(periods.size());
    for (int p : periods) {
        out.push_back(ema<float>(close, p));
    }
}
