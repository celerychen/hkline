#include "fiv_ts_ma.h"
#include "common.hpp"

// 纯价格类指标：内部全程 float，不升 double。
void compute_ma(const std::vector<float>& close,
                const std::vector<int>& periods,
                std::vector<std::vector<float>>& out) {
    out.clear();
    out.reserve(periods.size());
    for (int p : periods) {
        out.push_back(sma<float>(close, p));  // rolling(p).mean()，前 p-1 个 NaN
    }
}
