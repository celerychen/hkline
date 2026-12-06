// DMI / ADX / ADXR
//
// 「平滑类型」直接替换原来的 MA —— 不是叠加一层：
//
//   MA（默认）    经典口径，与公式层 CalcDMI 完全同式：
//                 +DM/-DM/TR 用 n 根环形缓冲增量滑窗求和；DX 用 m 根等权均值。
//                 这条路径保留旧的浮点运算顺序，保证与旧版逐位一致。
//
//   其它类型      把上面两处「等权均值」换成所选均线：
//                 PDI/MDI 的 +DM、-DM、TR 各按 n 期平滑后求比；
//                 DX 按 m 期平滑成 ADX。
//                 前 n-1 根统一留 NaN，预热段与 MA 口径对齐。
//
// 平滑复用 fivts_smooth::Smooth（已处理前导 NaN，语义对齐 Python 的 _smooth_*）。
#include "fiv_ts_dmi.h"

#include <algorithm>
#include <cmath>

#include "fiv_ts_smoother.h"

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

// +DM / -DM：新高幅度大于新低幅度才算上涨方向运动，反之亦然
inline void DirectionalMovesAt(const std::vector<float>& high,
                               const std::vector<float>& low,
                               size_t i, float& out_dmp, float& out_dmm) {
    float up = 0.f, down = 0.f;
    if (i > 0) {
        if (IsValid(high[i - 1])) up = high[i] - high[i - 1];
        if (IsValid(low[i - 1]))  down = low[i - 1] - low[i];
    }
    out_dmp = (up > 0.f && up > down) ? up : 0.f;
    out_dmm = (down > 0.f && down > up) ? down : 0.f;
}

} // namespace

DmiResult compute_dmi(const std::vector<float>& high,
                      const std::vector<float>& low,
                      const std::vector<float>& close,
                      int n,
                      int m,
                      fivts_smooth::Kind smooth_kind,
                      float beta,
                      float phase) {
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

    std::vector<float> dx_series(count, NAN);   // 预热段 NaN，有效段无 NaN

    if (smooth_kind == fivts_smooth::Kind::kMa) {
        // ═══ MA：经典口径（环形缓冲增量滑窗，与公式层 CalcDMI 完全同式）═══
        std::vector<float> ring_tr((size_t)win, 0.f);
        std::vector<float> ring_dp((size_t)win, 0.f);
        std::vector<float> ring_dm((size_t)win, 0.f);
        float sum_tr = 0.f, sum_dp = 0.f, sum_dm = 0.f;

        for (size_t i = 0; i < count; ++i) {
            const float tr = TrueRangeAt(high, low, close, i);
            float dmp = 0.f, dmm = 0.f;
            DirectionalMovesAt(high, low, i, dmp, dmm);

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

            if (i + 1 < (size_t)win) continue;   // 严格满窗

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
            // 无有效 TR 的极少数情况沿用旧口径按 0 参与平滑，避免整段 ADX 变 NaN
            dx_series[i] = IsValid(dx) ? dx : 0.f;
        }

        // ADX：同样走旧的环形缓冲（不用 sma_strict —— 它按 `s += x[i] - x[i-p]` 复合累加，
        // 浮点顺序不同会让曲线每点差 1e-5，渲染后线条位移 1px）
        std::vector<float> ring_dx((size_t)smooth, 0.f);
        float sum_dx = 0.f;
        int filled = 0;
        for (size_t i = 0; i < count; ++i) {
            if (!IsValid(dx_series[i])) continue;
            const size_t slot = i % (size_t)smooth;
            if (filled >= smooth) sum_dx -= ring_dx[slot];
            ring_dx[slot] = dx_series[i];
            sum_dx += ring_dx[slot];
            if (filled < smooth) ++filled;
            if (filled >= smooth) out.adx[i] = sum_dx / (float)smooth;
        }
    } else {
        // ═══ 其它类型：把上面两处「等权均值」直接换成所选均线 ═══
        // 前 n-1 根留 NaN，让递归类滤波器的起算点与 MA 口径的预热段对齐，
        // 否则 EMA/IIR 会从第 0 根就出值，曲线一直延伸到最左端。
        std::vector<float> tr_s(count, NAN), dp_s(count, NAN), dm_s(count, NAN);
        for (size_t i = (size_t)win - 1; i < count; ++i) {
            tr_s[i] = TrueRangeAt(high, low, close, i);
            DirectionalMovesAt(high, low, i, dp_s[i], dm_s[i]);
        }

        const std::vector<float> sm_tr = fivts_smooth::Smooth(tr_s, smooth_kind, win, beta, phase);
        const std::vector<float> sm_dp = fivts_smooth::Smooth(dp_s, smooth_kind, win, beta, phase);
        const std::vector<float> sm_dm = fivts_smooth::Smooth(dm_s, smooth_kind, win, beta, phase);

        for (size_t i = 0; i < count; ++i) {
            if (!IsValid(sm_tr[i]) || sm_tr[i] <= 0.f) continue;
            if (!IsValid(sm_dp[i]) || !IsValid(sm_dm[i])) continue;
            const float pdi = sm_dp[i] * 100.f / sm_tr[i];
            const float mdi = sm_dm[i] * 100.f / sm_tr[i];
            out.pdi[i] = pdi;
            out.mdi[i] = mdi;
            const float total = pdi + mdi;
            dx_series[i] = (total != 0.f) ? std::fabs(mdi - pdi) / total * 100.f : 0.f;
        }

        out.adx = fivts_smooth::Smooth(dx_series, smooth_kind, smooth, beta, phase);
    }

    // ── ADXR = (ADX_t + ADX_{t-m}) / 2 ──
    for (size_t i = (size_t)smooth; i < count; ++i) {
        if (IsValid(out.adx[i]) && IsValid(out.adx[i - (size_t)smooth]))
            out.adxr[i] = (out.adx[i] + out.adx[i - (size_t)smooth]) * 0.5f;
    }
    return out;
}
