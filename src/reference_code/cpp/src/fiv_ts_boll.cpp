#include "fiv_ts_boll.h"
#include "common.hpp"

// 纯价格类指标：输入 float，内部全程 float 计算，不升 double。
void compute_boll(const std::vector<float>& close,
                  int period,
                  float std_dev,
                  std::vector<float>& mid,
                  std::vector<float>& upper,
                  std::vector<float>& lower) {
    mid = sma<float>(close, period);                 // rolling(period).mean()
    std::vector<float> sd = rolling_std<float>(close, period, 1);  // rolling(period).std(), ddof=1
    size_t n = close.size();
    upper.assign(n, (float)NAN);
    lower.assign(n, (float)NAN);
    for (size_t i = 0; i < n; ++i) {
        if (sd[i] == sd[i]) {  // 非 NaN
            upper[i] = mid[i] + std_dev * sd[i];
            lower[i] = mid[i] - std_dev * sd[i];
        }
    }
}
