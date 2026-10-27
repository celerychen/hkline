#include "fiv_ts_macd.h"
#include "common.hpp"

// MACD：EMA 型，全程 float（纯价格指标，数据类型跟随输入）
MacdResult compute_macd(const std::vector<float>& close, int fast, int slow, int signal) {
    const size_t n = close.size();
    MacdResult r;
    r.dif.assign(n, (float)NAN);
    r.dea.assign(n, (float)NAN);
    r.bar.assign(n, (float)NAN);
    if (n == 0) return r;

    // 复用 common.hpp 的 ema（span=p, adjust=False 语义）
    const std::vector<float> ef = ema<float>(close, fast);
    const std::vector<float> es = ema<float>(close, slow);

    for (size_t i = 0; i < n; ++i) r.dif[i] = ef[i] - es[i];

    const std::vector<float> dea = ema<float>(r.dif, signal);
    for (size_t i = 0; i < n; ++i) {
        r.dea[i] = dea[i];
        r.bar[i] = (r.dif[i] - dea[i]) * (float)2.0;
    }
    return r;
}
