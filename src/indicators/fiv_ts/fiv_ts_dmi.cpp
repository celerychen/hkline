// DMI / ADX / ADXR：单遍 + 环形缓冲滑窗和（与公式层 CalcDMI 同口径）
#include "fiv_ts_dmi.h"

#include <algorithm>
#include <cmath>

namespace {

inline bool IsValid(float v) { return v == v; }

float TrueRangeAt(const std::vector<float>& high,
                  const std::vector<float>& low,
                  const std::vector<float>& close,
                  size_t i) {
    const float h = high[i];
    const float l = low[i];
    float tr = h - l;
    if (i > 0 && IsValid(close[i - 1])) {
        tr = std::max(tr, std::max(std::fabs(h - close[i - 1]),
                                   std::fabs(l - close[i - 1])));
    }
    return tr;
}

} // namespace

DmiResult compute_dmi(const std::vector<float>& high,
                      const std::vector<float>& low,
                      const std::vector<float>& close,
                      int n,
                      int m) {
    DmiResult out;
    const size_t count = std::min({high.size(), low.size(), close.size()});
    out.pdi.assign(count, NAN);
    out.mdi.assign(count, NAN);
    out.adx.assign(count, NAN);
    out.adxr.assign(count, NAN);
    if (count == 0) return out;

    int win = n > 0 ? n : 14;
    int smooth = m > 0 ? m : 6;
    if (win <= 0) win = 14;
    if (smooth <= 0) smooth = 6;

    std::vector<float> ring_tr((size_t)win, 0.f);
    std::vector<float> ring_dp((size_t)win, 0.f);
    std::vector<float> ring_dm((size_t)win, 0.f);
    float sum_tr = 0.f, sum_dp = 0.f, sum_dm = 0.f;

    std::vector<float> ring_dx((size_t)smooth, 0.f);
    float sum_dx = 0.f;
    int dx_count = 0;

    for (size_t i = 0; i < count; ++i) {
        const float tr = TrueRangeAt(high, low, close, i);

        float up_move = 0.f, down_move = 0.f;
        if (i > 0) {
            if (IsValid(high[i - 1])) up_move = high[i] - high[i - 1];
            if (IsValid(low[i - 1]))  down_move = low[i - 1] - low[i];
        }
        const float dmp = (up_move > 0.f && up_move > down_move) ? up_move : 0.f;
        const float dmm = (down_move > 0.f && down_move > up_move) ? down_move : 0.f;

        const size_t slot = i % (size_t)win;
        if (i >= (size_t)win) {
            sum_tr -= ring_tr[slot];
            sum_dp -= ring_dp[slot];
            sum_dm -= ring_dm[slot];
        }
        ring_tr[slot] = tr;
        ring_dp[slot] = dmp;
        ring_dm[slot] = dmm;
        sum_tr += tr;
        sum_dp += dmp;
        sum_dm += dmm;

        if (i + 1 < (size_t)win) continue;  // 严格满窗

        float pdi = NAN, mdi = NAN;
        if (sum_tr > 0.f) {
            pdi = sum_dp * 100.f / sum_tr;
            mdi = sum_dm * 100.f / sum_tr;
        }
        out.pdi[i] = pdi;
        out.mdi[i] = mdi;

        float dx = NAN;
        if (IsValid(pdi) && IsValid(mdi)) {
            const float total = pdi + mdi;
            dx = (total != 0.f) ? std::fabs(mdi - pdi) / total * 100.f : 0.f;
        }

        const size_t dx_slot = i % (size_t)smooth;
        if (dx_count >= smooth) sum_dx -= ring_dx[dx_slot];
        ring_dx[dx_slot] = IsValid(dx) ? dx : 0.f;
        sum_dx += ring_dx[dx_slot];
        if (dx_count < smooth) ++dx_count;

        if (dx_count >= smooth) {
            const float adx = sum_dx / (float)smooth;
            out.adx[i] = adx;
            if (i >= (size_t)smooth && IsValid(out.adx[i - (size_t)smooth]))
                out.adxr[i] = (adx + out.adx[i - (size_t)smooth]) * 0.5f;
        }
    }
    return out;
}
