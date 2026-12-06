#include "fiv_ts_chop.h"

#include "common.hpp"
#include "fiv_ts_max.h"
#include "fiv_ts_min.h"
#include "fiv_ts_smoother.h"

#include <algorithm>
#include <cmath>

namespace {

// 真实波幅 TR（与 Python pd.concat([H-L, |H-Cp|, |L-Cp|]).max(axis=1) 一致）。
std::vector<float> true_range(const std::vector<float>& high,
                              const std::vector<float>& low,
                              const std::vector<float>& close) {
    const size_t n = high.size();
    std::vector<float> tr(n, (float)NAN);
    for (size_t i = 0; i < n; ++i) {
        float hl = high[i] - low[i];
        if (i == 0) {
            tr[i] = hl;  // 前收缺失 -> pandas max 跳过 NaN
        } else {
            float hc = std::fabs(high[i] - close[i - 1]);
            float lc = std::fabs(low[i] - close[i - 1]);
            tr[i] = std::max(hl, std::max(hc, lc));
        }
    }
    return tr;
}

// 滚动和（**严格窗口**，对齐 pandas rolling(w).sum()）：前 w-1 个为 NaN。
//
// ⚠ 与库内其它算子的"无 NaN 扩展窗口"约定不同，这里**必须**用严格口径：
//   Python 的 CHOP 序列前 window-1 根是 NaN，而后续的均线平滑（EMA/IIR/ONE_EURO/JMA）
//   是**无限记忆**滤波器 —— 平滑的起算点必须与 Python 一致，否则整条曲线的
//   收敛值都不同（实测 CHOP+EMA 与 Python 差 10.19，相对误差 21%）。
//   MA 是有限记忆窗口，起点只影响前 p 个点（实测差 9.7e-5），不受影响。
std::vector<float> rolling_sum(const std::vector<float>& x, int w) {
    const size_t n = x.size();
    std::vector<float> out(n, (float)NAN);
    if (w <= 0 || n == 0) return out;
    const size_t ww = (size_t)w;
    if (n < ww) return out;                       // 样本不足一个窗口：全 NaN

    for (size_t i = ww - 1; i < n; ++i) {         // 窗口内重算
        float s = 0.f;
        for (size_t j = i + 1 - ww; j <= i; ++j) s += x[j];
        out[i] = s;
    }
    return out;
}

inline bool is_none(const std::string& s) { return s.empty() || s == "NONE"; }

}  // namespace

ChopResult compute_chop(const std::vector<float>& high,
                        const std::vector<float>& low,
                        const std::vector<float>& close,
                        int window,
                        const std::string& ma_type,
                        int ma_period,
                        float ma_beta,
                        float ma_phase) {
    const size_t n = high.size();
    ChopResult res;
    res.chop.assign(n, (float)NAN);
    res.chop_ma.assign(n, (float)NAN);
    if (window < 2 || n == 0) return res;

    // 三者均为**严格窗口**版（对齐 pandas rolling）：前 window-1 根为 NaN。
    // 这样 CHOP 序列本身与 Python 同构，后续均线平滑的起算点才能一致。
    const std::vector<float> tr = true_range(high, low, close);
    // 严格窗口（对齐 pandas）：前 window-1 根为 NaN
    const std::vector<float> atr_sum = rolling_sum(tr, window);
    const std::vector<float> hh = fiv_ts_max_strict(high, window);
    const std::vector<float> ll = fiv_ts_min_strict(low, window);

    const float lg_w = std::log10((float)window);
    for (size_t i = 0; i < n; ++i) {
        float denom = hh[i] - ll[i];
        if (!(atr_sum[i] == atr_sum[i]) || !(denom == denom) || denom == 0.f) continue;
        res.chop[i] = 100.f * std::log10(atr_sum[i] / denom) / lg_w;
    }

    if (is_none(ma_type) || ma_period < 1) return res;
    // 统一走 smoother：MA / EMA / IIR / ONE_EURO / JMA 全部分支齐备
    // （原实现只有 MA / EMA，IIR / ONE_EURO / JMA 会静默输出全 NaN）。
    const fivts_smooth::Kind kind = fivts_smooth::ParseKind(ma_type);
    if (kind == fivts_smooth::Kind::kNone) return res;
    res.chop_ma = fivts_smooth::Smooth(res.chop, kind, ma_period, ma_beta, ma_phase);
    return res;
}
