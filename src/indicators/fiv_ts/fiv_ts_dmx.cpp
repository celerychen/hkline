#include "fiv_ts_dmx.h"

#include "common.hpp"
#include "fiv_ts_smoother.h"

#include <algorithm>
#include <cmath>

namespace {

// 对 +DM / -DM / TR 做一次平滑后裁剪到非负。
// 三条输入序列逐根有定义（首根 +DM/-DM 为 0、TR 为 H-L），无 NaN，故可直接整段平滑。
//
// ⚠ 原实现是 `(upper(ma_type) == "MA") ? sma : ema` 的二分：IIR / ONE_EURO / JMA
//   会被**静默按 EMA 计算** —— 不报错、不出 NaN，数值是错的。
//   现统一走 smoother，五个分支全部真实生效。
std::vector<float> smooth_component(const std::vector<float>& x,
                                    const std::string& ma_type,
                                    int window,
                                    float beta,
                                    float phase) {
    std::vector<float> y = fivts_smooth::Smooth(
        x, fivts_smooth::ParseKind(ma_type), window, beta, phase);
    for (size_t i = 0; i < y.size(); ++i) {
        if (y[i] == y[i]) y[i] = std::max(y[i], 0.f);  // np.maximum(sm, 0.0)
    }
    return y;
}

}  // namespace

std::vector<float> compute_dmx(const std::vector<float>& high,
                               const std::vector<float>& low,
                               const std::vector<float>& close,
                               int window,
                               const std::string& ma_type,
                               float ma_beta,
                               float ma_phase) {
    const size_t n = high.size();
    std::vector<float> out(n, (float)NAN);
    if (window < 2 || n == 0) return out;

    std::vector<float> plus_dm(n, 0.f), minus_dm(n, 0.f), tr(n, 0.f);
    for (size_t i = 0; i < n; ++i) {
        float hl = high[i] - low[i];
        if (i == 0) {
            // 前值缺失：up/down 为 NaN -> 比较为假 -> +DM/-DM 取 0；TR 退化为 H-L
            tr[i] = hl;
            continue;
        }
        float up = high[i] - high[i - 1];
        float down = low[i - 1] - low[i];
        if (up > down && up > 0.f) plus_dm[i] = up;
        if (down > up && down > 0.f) minus_dm[i] = down;
        float hc = std::fabs(high[i] - close[i - 1]);
        float lc = std::fabs(low[i] - close[i - 1]);
        tr[i] = std::max(hl, std::max(hc, lc));
    }

    const std::vector<float> sm_plus = smooth_component(plus_dm, ma_type, window, ma_beta, ma_phase);
    const std::vector<float> sm_minus = smooth_component(minus_dm, ma_type, window, ma_beta, ma_phase);
    const std::vector<float> sm_tr = smooth_component(tr, ma_type, window, ma_beta, ma_phase);

    for (size_t i = 0; i < n; ++i) {
        // sm(TR) 为 0（横盘无波幅）时退化为 NaN
        if (!(sm_tr[i] == sm_tr[i]) || sm_tr[i] == 0.f) continue;
        float pdi = 100.f * sm_plus[i] / sm_tr[i];
        float mdi = 100.f * sm_minus[i] / sm_tr[i];
        float denom = pdi + mdi;
        if (!(denom == denom) || !(pdi == pdi) || !(mdi == mdi)) continue;
        out[i] = (denom == 0.f) ? 0.f : (pdi - mdi) / denom;
    }
    return out;
}
