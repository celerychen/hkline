#include "fiv_ts_supertrend.h"
#include "fiv_ts_atr.h"
#include <cmath>

namespace {

// 从下标 start 开始跑 SuperTrend 的方向/轨道递推，其余位置保持 NaN。
// 轨道是棘轮式递推（只朝有利方向收紧），因此起点一变后面全变 —— 所以调用方按"正式段 / 预热段"分两次跑。
void st_run(const std::vector<float>& high,
            const std::vector<float>& low,
            const std::vector<float>& close,
            const std::vector<float>& atr,
            float multiplier,
            size_t start,
            SuperTrendResult& r) {
    const size_t n = close.size();
    if (start >= n) return;

    float prev_up = 0.f, prev_low = 0.f;
    int prev_trend = 0;   // 0 = 尚未确定

    for (size_t i = start; i < n; ++i) {
        if (std::isnan(atr[i])) { prev_up = 0.f; prev_low = 0.f; prev_trend = 0; continue; }

        const float hl2 = (high[i] + low[i]) * (float)0.5;
        const float u = hl2 + multiplier * atr[i];
        const float l = hl2 - multiplier * atr[i];
        const float c = close[i];

        float fu, fl;
        int trend;
        if (prev_trend == 0) {
            // 首根有效 bar：默认初始化为多头
            fu = u;
            fl = l;
            trend = 1;
        } else {
            const float c_prev = close[i - 1];
            // 棘轮：只朝有利方向收紧
            fu = ((u < prev_up) || (c_prev > prev_up)) ? u : prev_up;
            fl = ((l > prev_low) || (c_prev < prev_low)) ? l : prev_low;
            // 趋势判定
            if (prev_trend == 1)
                trend = (c > fl) ? 1 : -1;
            else
                trend = (c < fu) ? -1 : 1;
        }

        // 翻转信号
        if (prev_trend == 1 && trend == -1)
            r.signal[i] = (float)-1.0;   // 多 -> 空：卖
        else if (prev_trend == -1 && trend == 1)
            r.signal[i] = (float)1.0;    // 空 -> 多：买

        r.upper[i] = fu;
        r.lower[i] = fl;
        r.dir[i] = (float)trend;
        r.st[i] = (trend == 1) ? fl : fu;

        prev_up = fu;
        prev_low = fl;
        prev_trend = trend;
    }
}

}  // namespace

// SuperTrend：全程 float；ATR 复用 fiv_ts_atr（TR 的 period 日 SMA，同 Python atr.py）。
//
// 无 NaN 版：ATR 现在从第 1 根就有值（预热段是扩展均值），但轨道/方向是棘轮递推，
// 起点一变后面全变。所以：
//   · 正式段仍从 atr_period-1 起算（与 Python 完全一致，值不变）；
//   · 下标 < atr_period-1 用同一起点 0 独立递推一遍，仅用于填空。
SuperTrendResult compute_supertrend(const std::vector<float>& high,
                                    const std::vector<float>& low,
                                    const std::vector<float>& close,
                                    int atr_period,
                                    float multiplier) {
    const size_t n = close.size();
    SuperTrendResult r;
    r.st.assign(n, (float)NAN);
    r.dir.assign(n, (float)NAN);
    r.upper.assign(n, (float)NAN);
    r.lower.assign(n, (float)NAN);
    r.signal.assign(n, (float)NAN);
    if (n == 0 || atr_period < 1) return r;

    const std::vector<float> atr = compute_atr(high, low, close, atr_period);

    // 正式段起点 = Python 的 lookback（atr_period-1）
    size_t s = (size_t)atr_period - 1;
    if (s < n) {
        while (s < n && std::isnan(atr[s])) ++s;
        st_run(high, low, close, atr, multiplier, s, r);
    } else {
        s = n;
    }

    // 预热段 [0, s)：从 0 独立递推，仅填空
    if (s > 0) {
        SuperTrendResult tmp;
        tmp.st.assign(n, (float)NAN);
        tmp.dir.assign(n, (float)NAN);
        tmp.upper.assign(n, (float)NAN);
        tmp.lower.assign(n, (float)NAN);
        tmp.signal.assign(n, (float)NAN);
        st_run(high, low, close, atr, multiplier, 0, tmp);
        for (size_t i = 0; i < s; ++i) {
            r.st[i] = tmp.st[i];
            r.dir[i] = tmp.dir[i];
            r.upper[i] = tmp.upper[i];
            r.lower[i] = tmp.lower[i];
            r.signal[i] = tmp.signal[i];
        }
    }
    return r;
}
