#include "fiv_ts_vol.h"
#include "common.hpp"

// 成交量均线：直接复用 common.hpp 的 sma 模板，按 double 实例化。
std::vector<double> compute_vol_ma(const std::vector<double>& volume, int period) {
    return sma<double>(volume, period);
}
