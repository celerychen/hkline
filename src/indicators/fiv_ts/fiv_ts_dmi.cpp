// DMI / ADX / ADXR：第一遍出 +DI/-DI/DX，第二遍按平滑类型把 DX 平滑成 ADX。
// 「DX → ADX」这一步复用 fivts_smooth::Smooth（与 CHOP/DMX/MA_INVERSE 同一套平滑器），
// 默认 MA（= 严格满窗等权均值），与公式层 CalcDMI 的口径完全一致。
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

    std::vector<float> ring_tr((size_t)win, 0.f);
    std::vector<float> ring_dp((size_t)win, 0.f);
    std::vector<float> ring_dm((size_t)win, 0.f);
    float sum_tr = 0.f, sum_dp = 0.f, sum_dm = 0.f;

    // DX 序列：预热段保持 NaN（供平滑器跳过），有效段无 NaN
    std::vector<float> dx_series(count, NAN);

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
        // 无有效 TR 的极少数情况沿用旧口径按 0 参与平滑，避免整段 ADX 变 NaN
        dx_series[i] = IsValid(dx) ? dx : 0.f;
    }

    // ── DX → ADX ──
    if (smooth_kind == fivts_smooth::Kind::kMa) {
        // MA 走旧口径的环形缓冲增量滑窗（与公式层 CalcDMI 完全同式）。
        // 不用统一的 sma_strict：它按 `s += x[i] - x[i-p]` 复合累加，浮点累积顺序不同，
        // 会让曲线在每个点上差 1e-5 量级 —— 渲染后线条位移 1px，与旧版出图不再逐像素一致。
        std::vector<float> ring((size_t)smooth, 0.f);
        float sum = 0.f;
        int filled = 0;
        for (size_t i = 0; i < count; ++i) {
            if (!IsValid(dx_series[i])) continue;
            const size_t slot = i % (size_t)smooth;
            if (filled >= smooth) sum -= ring[slot];
            ring[slot] = dx_series[i];
            sum += ring[slot];
            if (filled < smooth) ++filled;
            if (filled >= smooth) out.adx[i] = sum / (float)smooth;
        }
    } else {
        // EMA / IIR / ONE_EURO / JMA：复用统一平滑器（已处理前导 NaN，语义对齐 Python）
        out.adx = fivts_smooth::Smooth(dx_series, smooth_kind, smooth, beta, phase);
    }

    // ── ADXR = (ADX_t + ADX_{t-m}) / 2 ──
    for (size_t i = (size_t)smooth; i < count; ++i) {
        if (IsValid(out.adx[i]) && IsValid(out.adx[i - (size_t)smooth]))
            out.adxr[i] = (out.adx[i] + out.adx[i - (size_t)smooth]) * 0.5f;
    }
    return out;
}
