#include "fiv_ts_ma_inverse.h"
#include "common.hpp"
#include "fiv_ts_jma.h"
#include "fiv_ts_smoother.h"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace {

// 标准正态 CDF —— 替代 scipy.stats.norm.cdf(x)
// 用 erff（float 版）：输出随后被量化为 float，double 精度在此无收益。
inline float norm_cdf(float x) {
    return 0.5f * (1.0f + std::erff(x / std::sqrt(2.0f)));
}

inline std::string to_upper(std::string s) {
    for (char& c : s) c = (char)std::toupper((unsigned char)c);
    return s;
}

// 统一均线分发（对应 ma_inverse.py::compute_ma）。
// 五种类型全部真实生效（MA / EMA / IIR / ONE_EURO / JMA），
// 统一走 fivts_smooth 分派；beta 供 IIR/ONE_EURO，phase 供 JMA。
std::vector<float> compute_ma(const std::vector<float>& close, const std::string& ma_type,
                              int N, float beta, float phase) {
    const fivts_smooth::Kind kind = fivts_smooth::ParseKind(ma_type);
    return fivts_smooth::Smooth(close, kind, N, beta, phase);
}

// 滚动经验分位（NONPARAM）：窗口内平均秩 / 窗口样本数
// 对应 pandas rolling(M).rank(pct=True)，默认 method='average'。
// 预热段（不足 M 根）用"已有数据"的秩次，不输出 NaN。
std::vector<float> rolling_rank_pct(const std::vector<float>& x, int p) {
    const size_t n = x.size();
    std::vector<float> out(n, NAN);
    if (p <= 0 || n == 0) return out;
    for (size_t i = 0; i < n; ++i) {
        const size_t cnt = (i + 1 < (size_t)p) ? i + 1 : (size_t)p;   // 预热：窗口只含已有数据
        const float v = x[i];
        long less = 0, equal = 0;
        for (size_t j = i + 1 - cnt; j <= i; ++j) {
            if (x[j] < v)        ++less;
            else if (x[j] == v)  ++equal;
        }
        const float rank_avg = (float)less + ((float)equal + 1.0f) / 2.0f;
        out[i] = rank_avg / (float)cnt;
    }
    return out;
}

}  // namespace

std::vector<float> ma_inverse_quantile(const std::vector<float>& close,
                                       const std::string& ma_type,
                                       int N, int M,
                                       float beta, float phase,
                                       const std::string& dist,
                                       std::vector<float>& ma_out,
                                       size_t* q_start) {
    const size_t n = close.size();
    std::vector<float> q(n, NAN);
    ma_out = compute_ma(close, ma_type, N, beta, phase);

    // 1. 价均比 ratio = close / ma（ma 为 NaN 处保持 NaN）
    std::vector<float> ratio(n, NAN);
    size_t first_valid = n;
    for (size_t i = 0; i < n; ++i) {
        if (std::isnan(ma_out[i])) continue;
        ratio[i] = close[i] / ma_out[i];
        if (i < first_valid) first_valid = i;
    }
    if (first_valid >= n) return q;

    // Python 语义下 q 的首个有效下标：均线的 lookback + 滚动窗口 (M-1)。
    //   MA / JMA 的 lookback 是 N-1（Python 侧 JMA 会遮蔽前 N-1 个），EMA 从 0 起。
    if (q_start) {
        const std::string mt = to_upper(ma_type);
        const size_t ma_lb = (mt == "MA" || mt == "JMA") ? (size_t)(N > 0 ? N - 1 : 0) : 0;
        const size_t s = ma_lb + (size_t)(M > 0 ? M - 1 : 0);
        *q_start = (s < n) ? s : n;
    }

    // 子序列（first_valid 起连续有效）：滚动窗口一旦越过 first_valid 就不含 NaN，
    // 因此可直接在干净子序列上滚动，结果与 pandas 对整列 rolling(M) 一致。
    const std::string d = to_upper(dist);

    if (d == "NONPARAM") {
        if (first_valid == 0) return rolling_rank_pct(ratio, M);   // 整列都有效，不必切片
        std::vector<float> sub(ratio.begin() + (long)first_valid, ratio.end());
        std::vector<float> rank = rolling_rank_pct(sub, M);
        for (size_t j = 0; j < sub.size(); ++j) q[first_valid + j] = rank[j];
        return q;
    }

    // 2. GAUSS 直接用 ratio；LOGGAUSS 先取自然对数
    std::vector<float> base(n, NAN);
    for (size_t i = first_valid; i < n; ++i) {
        base[i] = (d == "LOGGAUSS") ? std::log(ratio[i]) : ratio[i];
    }

    // 3. 过去 M 根的滚动均值与滚动总体标准差（ddof=0，同 Python std(ddof=0)）
    std::vector<float> roll_mean = sma_from(base, first_valid, M);          // 不复制子序列
    std::vector<float> roll_std  = rolling_std_from(base, first_valid, M, 0);

    // 4~5. z-score 标准化后取标准正态 CDF（数组已是全长，按下标直接取）
    for (size_t j = first_valid; j < n; ++j) {
        if (std::isnan(roll_mean[j]) || std::isnan(roll_std[j])) continue;
        // 预热段只有 1 个样本时 std=0（无从标准化）→ 取中性 z=0，即 CDF=0.5，不输出 NaN
        const float z = (roll_std[j] == 0.f) ? 0.f : (base[j] - roll_mean[j]) / roll_std[j];
        q[j] = norm_cdf(z);
    }
    return q;
}

std::vector<float> smooth_quantile(const std::vector<float>& q,
                                   const std::string& smooth,
                                   int N, float beta, float phase,
                                   size_t seed_from) {
    const size_t n = q.size();
    const std::string sm = to_upper(smooth);
    if (sm == "NONE") return q;  // 与 Python 同：NONE 直接返回原始序列

    // 支持 JMA / ONE_EURO / IIR（Python 的 VALID_SMOOTH）；未知类型返回全 NaN
    const fivts_smooth::Kind kind = fivts_smooth::ParseKind(sm);
    if (kind != fivts_smooth::Kind::kJma &&
        kind != fivts_smooth::Kind::kOneEuro &&
        kind != fivts_smooth::Kind::kIir) {
        return std::vector<float>(n, NAN);
    }

    std::vector<float> out(n, NAN);

    // 首个有效 q
    size_t fv = 0;
    while (fv < n && std::isnan(q[fv])) ++fv;
    if (fv >= n) return out;

    // 正式段：递推种子固定在 seed_from（Python 的 q 首个有效点），值才与基准一致
    size_t s = (seed_from > fv) ? seed_from : fv;
    while (s < n && std::isnan(q[s])) ++s;

    // 在 q[s..] 子序列上跑滤波器（切片等价 Python 的"新建滤波器跑子序列"）
    const std::vector<float> body(q.begin() + (long)s, q.end());
    const std::vector<float> body_out =
        fivts_smooth::Smooth(body, kind, N, beta, phase);
    for (size_t i = 0; i < body_out.size(); ++i) {
        float v = body_out[i];
        if (!std::isnan(v)) v = std::min(1.0f, std::max(0.0f, v));  // clip 到 [0,1]
        out[s + i] = v;
    }

    // 预热段 [0, s)：同一滤波器从 fv 独立递推一遍，仅填空（不影响 s 起的值）
    if (s > fv) {
        const std::vector<float> head(q.begin() + (long)fv, q.begin() + (long)s);
        const std::vector<float> head_out =
            fivts_smooth::Smooth(head, kind, N, beta, phase);
        for (size_t i = 0; i < head_out.size(); ++i) {
            float v = head_out[i];
            if (!std::isnan(v)) v = std::min(1.0f, std::max(0.0f, v));
            out[fv + i] = v;
        }
    }
    return out;
}
