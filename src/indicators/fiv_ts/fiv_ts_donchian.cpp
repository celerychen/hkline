#include "fiv_ts_donchian.h"
#include "common.hpp"
#include "fiv_ts_max.h"
#include "fiv_ts_min.h"
#include <cmath>
#include <algorithm>

void compute_donchian(const std::vector<float>& high,
                      const std::vector<float>& low,
                      int window,
                      std::vector<float>& upper,
                      std::vector<float>& lower,
                      std::vector<float>& mid) {
    upper = fiv_ts_max(high, window);
    lower = fiv_ts_min(low, window);
    size_t n = high.size();
    mid.assign(n, (float)NAN);
    for (size_t i = 0; i < n; ++i) {
        if (upper[i] == upper[i]) mid[i] = (upper[i] + lower[i]) / 2.0f;
    }
}
