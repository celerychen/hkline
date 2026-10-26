#include "KLineData.h"
#include <algorithm>
#include <cmath>

namespace indicator {

std::vector<float> MA(const KLineSeries& bars, int period) {
    std::vector<float> out(bars.size(), NaNf());
    if (period <= 0 || bars.empty()) return out;
    float sum = 0.f;
    for (size_t i = 0; i < bars.size(); ++i) {
        sum += bars[i].close;
        if ((int)i >= period) sum -= bars[i - period].close;
        if ((int)i >= period - 1) out[i] = sum / (float)period;
    }
    return out;
}

std::vector<float> EMA(const KLineSeries& bars, int period) {
    std::vector<float> out(bars.size(), NaNf());
    if (period <= 0 || bars.empty()) return out;
    float k = 2.f / (period + 1.f);
    float ema = bars[0].close;
    out[0] = ema;
    for (size_t i = 1; i < bars.size(); ++i) {
        ema = bars[i].close * k + ema * (1.f - k);
        out[i] = ema;
    }
    return out;
}

MACDResult CalcMACD(const KLineSeries& bars, int fast, int slow, int signal) {
    MACDResult r;
    size_t n = bars.size();
    r.dif.assign(n, NaNf());
    r.dea.assign(n, NaNf());
    r.macd.assign(n, NaNf());
    if (n == 0 || fast <= 0 || slow <= 0 || signal <= 0) return r;

    float kf = 2.f / (fast + 1.f);
    float ks = 2.f / (slow + 1.f);
    float kd = 2.f / (signal + 1.f);
    float ef = bars[0].close;
    float es = bars[0].close;
    float dea = 0.f;

    for (size_t i = 0; i < n; ++i) {
        if (i > 0) {
            ef = bars[i].close * kf + ef * (1.f - kf);
            es = bars[i].close * ks + es * (1.f - ks);
        }
        float dif = ef - es;
        dea = dif * kd + dea * (1.f - kd);
        r.dif[i]  = dif;
        r.dea[i]  = dea;
        r.macd[i] = 2.f * (dif - dea);
    }
    return r;
}

KDJResult CalcKDJ(const KLineSeries& bars, int n, int m1, int m2) {
    KDJResult r;
    size_t total = bars.size();
    r.k.assign(total, NaNf());
    r.d.assign(total, NaNf());
    r.j.assign(total, NaNf());
    if (total == 0 || n <= 0 || m1 <= 0 || m2 <= 0) return r;

    float k = 50.f;
    float d = 50.f;
    for (size_t i = 0; i < total; ++i) {
        int start = (int)i - n + 1;
        if (start < 0) start = 0;
        float hi = -1e30f;
        float lo = 1e30f;
        for (int t = start; t <= (int)i; ++t) {
            hi = std::max(hi, bars[t].high);
            lo = std::min(lo, bars[t].low);
        }
        float rsv = (hi > lo) ? (bars[i].close - lo) / (hi - lo) * 100.f : 50.f;
        k = (k * (m1 - 1) + rsv) / m1;
        d = (d * (m2 - 1) + k) / m2;
        r.k[i] = k;
        r.d[i] = d;
        r.j[i] = 3.f * k - 2.f * d;
    }
    return r;
}

std::vector<float> RSI(const KLineSeries& bars, int period) {
    std::vector<float> out(bars.size(), NaNf());
    if (period <= 0 || bars.size() < 2) return out;

    float gain = 0.f;
    float loss = 0.f;
    for (size_t i = 1; i < bars.size(); ++i) {
        float diff = bars[i].close - bars[i - 1].close;
        float g = diff > 0.f ? diff : 0.f;
        float l = diff < 0.f ? -diff : 0.f;
        if ((int)i <= period) {
            gain += g;
            loss += l;
        } else {
            gain = (gain * (period - 1) + g) / period;
            loss = (loss * (period - 1) + l) / period;
        }
        if ((int)i >= period) {
            out[i] = (gain + loss > 0.f) ? gain / (gain + loss) * 100.f : 50.f;
        }
    }
    return out;
}

BOLLResult CalcBOLL(const KLineSeries& bars, int period, float k) {
    BOLLResult r;
    size_t n = bars.size();
    r.upper.assign(n, NaNf());
    r.mid.assign(n, NaNf());
    r.lower.assign(n, NaNf());
    if (period <= 0) return r;

    for (size_t i = 0; i < n; ++i) {
        if ((int)i < period - 1) continue;
        float sum = 0.f;
        for (int t = (int)i - period + 1; t <= (int)i; ++t) sum += bars[t].close;
        float mid = sum / (float)period;
        float var = 0.f;
        for (int t = (int)i - period + 1; t <= (int)i; ++t) {
            float d = bars[t].close - mid;
            var += d * d;
        }
        float sd = std::sqrt(var / (float)period);
        r.mid[i]   = mid;
        r.upper[i] = mid + k * sd;
        r.lower[i] = mid - k * sd;
    }
    return r;
}

} // namespace indicator
