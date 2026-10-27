#include "fiv_ts_rsrs.h"
#include <cmath>

namespace {

// Python: EPS = np.float32(1e-8)（先转 float32，再参与后续 float64 比较/赋值）
const double kEps = (double)(1e-8f);

inline bool is_nan(float v) { return v != v; }

// pandas rolling(M, min_periods=1) 语义的标准化：
//   窗口按行取 M 根，NaN 不计入有效样本；均值需 >=1 个有效样本，
//   标准差取 ddof=1 故需 >=2 个有效样本（Python 侧 std 再 replace(0, nan)）。
//
// 复杂度：O(1)/根。窗口内维护 cnt / Σx / Σx² 三个量，右端进一个、左端出一个，
// 不做「每根 K 线把整个 M 窗口重扫一遍」的 O(M)/根。M=600 时实测 1.11us/根 -> 0.02us/根。
// 精度（重要）：这里的累加用 double，**不是**"过度保守升精度"，而是对齐 pandas 的累加口径。
//   pandas 的 rolling 聚合内部用 float64 累加器（输入/输出 dtype 仍是 float32）。
//   实测把累加改回 float32：与基准偏 5.705e-02、3 个超差点 → compare.py FAIL；
//   用 double：偏 5.0e-06（约 200 倍余量）→ PASS。
//   ⚠ 本指标两段的"正确 dtype"恰好相反，但都不是随便选的：
//     · 回归段 5 个和 → 必须 float32（numba 对 float32 数组 .sum()，见下）
//     · 标准化段 Σx/Σx² → 必须 double（pandas 内部 float64 累加）
//   若将来要严格"纯价格全 float32"，得连基准一起改成 float32 累加口径。
std::vector<float> rolling_zscore(const std::vector<float>& x, int M) {
    const int n = (int)x.size();
    std::vector<float> out(n, (float)NAN);
    if (M <= 0) return out;
    double s = 0.0;      // 窗口内有效样本和
    double s2 = 0.0;     // 窗口内有效样本平方和
    int cnt = 0;         // 有效样本数
    for (int i = 0; i < n; ++i) {
        const float xi = x[i];
        if (!is_nan(xi)) {                        // 右端进窗
            s += (double)xi;
            s2 += (double)xi * (double)xi;
            ++cnt;
        }
        if (i >= M) {                             // 左端出窗
            const float xo = x[i - M];
            if (!is_nan(xo)) {
                s -= (double)xo;
                s2 -= (double)xo * (double)xo;
                --cnt;
            }
        }
        if (is_nan(xi) || cnt < 2) continue;      // 当前点无效 / ddof=1 需 >=2 样本
        const double mean = s / (double)cnt;
        double var = (s2 - s * s / (double)cnt) / (double)(cnt - 1);
        if (var < 0.0) var = 0.0;                 // 仅抵消舍入导致的微小负值
        const double sd = std::sqrt(var);
        if (sd == 0.0) continue;                  // 与 replace(0, np.nan) 对齐
        out[i] = (float)(((double)xi - mean) / sd);
    }
    return out;
}

// 滚动一元回归 high = alpha + beta * low（对应 ts_regression.ts_linear_regress）。
// 起点 start 起逐根外推；窗口长度 = min(N, 已有样本数) ——
//   正式段（i >= N-1）窗口恒为 N，与 Python 逐位一致；
//   预热段（i < N-1）用"已有数据"回归，只为把前面的空位填上。
// 精度特征与 Python（numba，float32）一致：
//   * 窗口内 5 个和按 float32 顺序累加（numba 的 sliding_window_view.sum(axis=1) 为顺序累加）；
//   * 含整型标量（window / 2）的乘法在 float64 上完成，数组间乘法（sum_x*sum_y 等）为 float32，
//     出口 beta / alpha / ss_res / ss_tot 为 float32。
// 该精度特征不可随意"优化"：numer/denom 存在严重抵消（W*Σx² 与 (Σx)² 量级 ~1e9 而差 ~1e4），
// 换成 pairwise 求和或全 float64 会与基准产生 1e-2 量级偏差。
void ols_fill(const std::vector<float>& low,
              const std::vector<float>& high,
              int N,
              RsrsResult& res) {
    const size_t n = low.size();
    for (size_t i = 0; i < n; ++i) {
        // 单点回归无意义：斜率取 1（low~high 同一量级），R² 取 0
        if (i == 0) {
            res.beta[0] = 1.f;
            res.beta_r2[0] = 0.f;
            continue;
        }
        const size_t cnt = (i + 1 < (size_t)N) ? i + 1 : (size_t)N;   // 预热段窗口=已有样本数
        const size_t b = i + 1 - cnt;

        // ── 窗口内 float32 顺序累加 ──
        float sum_x = 0.f, sum_y = 0.f, sum_xy = 0.f, sum_x2 = 0.f, sum_y2 = 0.f;
        for (size_t j = b; j <= i; ++j) {
            const float x = low[j];
            const float y = high[j];
            const float xy = x * y;   // 逐项先舍入到 float32 再累加
            const float xx = x * x;
            const float yy = y * y;
            sum_x += x;
            sum_y += y;
            sum_xy += xy;
            sum_x2 += xx;
            sum_y2 += yy;
        }

        // ── 斜率 / 截距 / R² ──
        const float sxsy = sum_x * sum_y;          // 数组间乘法：float32
        const float sx2_ = sum_x * sum_x;
        double numer = (double)cnt * (double)sum_xy - (double)sxsy;
        double denom = (double)cnt * (double)sum_x2 - (double)sx2_;
        if (std::fabs(denom) < kEps) denom = kEps;

        const float beta = (float)(numer / denom);
        const float bsx = beta * sum_x;            // float32
        const float alpha = (float)((double)(sum_y - bsx) / (double)cnt);

        const double a = (double)alpha;
        const double bb = (double)beta;
        const double bbxx = (double)(float)(beta * beta * sum_x2);  // 全数组乘法：float32
        const float ss_res = (float)((double)sum_y2
                                     - 2.0 * a * (double)sum_y
                                     - 2.0 * bb * (double)sum_xy
                                     + (double)cnt * a * a
                                     + 2.0 * a * bb * (double)sum_x
                                     + bbxx);
        const float ss_tot = (float)((double)sum_y2 - (double)(float)(sum_y * sum_y) / (double)cnt);
        double st = (double)ss_tot;
        if (std::fabs(st) < kEps) st = kEps;

        double r2 = 1.0 - (double)(float)(ss_res / (float)st);   // 除法在 float32 上完成
        if (r2 < 0.0) r2 = 0.0;
        if (r2 > 1.0) r2 = 1.0;
        const float r2f = (float)r2;

        res.beta[i] = beta;
        res.beta_r2[i] = beta * r2f;               // 右偏斜率 = beta * r2
    }
}

}  // namespace

// 说明（无 NaN 版）：beta / beta_r2 的预热段用"已有数据"的扩展回归填满；
// 但 zscore 是滚动 M 日标准化，若把预热 beta 也计入样本，**后面 600 根的均值和方差都会变**。
// 因此 zscore 的正式段仍基于"只含完整回归窗口"的严格 beta 计算（与原来逐位一致），
// 前 N-1 根另用扩展 beta 的 zscore 填空。
RsrsResult compute_rsrs(const std::vector<float>& low,
                        const std::vector<float>& high,
                        int N,
                        int M) {
    const size_t n = low.size();
    RsrsResult res;
    res.beta.assign(n, (float)NAN);
    res.beta_r2.assign(n, (float)NAN);
    res.zscore.assign(n, (float)NAN);
    if (n == 0 || high.size() != n || N < 3) return res;

    // ── 扩展回归（beta / beta_r2 全列有值）──
    ols_fill(low, high, N, res);

    // ── 严格 beta：仅保留完整回归窗口（i >= N-1），供正式段 zscore 使用 ──
    std::vector<float> beta_strict(res.beta);
    const size_t warm = ((size_t)N - 1 < n) ? (size_t)N - 1 : n;
    for (size_t i = 0; i < warm; ++i) beta_strict[i] = (float)NAN;

    std::vector<float> z_official = rolling_zscore(beta_strict, M);
    if (warm >= n) return res;                       // 数据不足一个回归窗口：zscore 无从谈起

    // 预热段：用扩展 beta 的 zscore 填空（不影响正式段）
    if (warm > 0) {
        std::vector<float> z_warm = rolling_zscore(res.beta, M);
        for (size_t i = 0; i < warm; ++i) res.zscore[i] = z_warm[i];
    }
    for (size_t i = warm; i < n; ++i) res.zscore[i] = z_official[i];

    // 首个点只有 1 个样本，zscore 无定义 → 取中性 0
    res.zscore[0] = 0.f;
    return res;
}
