#include "fiv_ts_jma.h"
#include <cmath>
#include <algorithm>

// 纯价格类指标：输入为 float，内部全程以 float 计算（数据类型跟随数据，不升 double）。
// 逐行对应 jma.py::_calc_jma 的推导：
//   power recursion -> Jurik volatility bands -> 自适应 alpha -> 三阶段滤波。
//
// start 参数：从 close[start] 起递推（种子 jma[start]=close[start]），
// 滚动均值窗口的边界也以 start 为下限 —— 等价于对 close[start..] 求 JMA 再写回。
// start = 0 即全序列版本。
std::vector<float> compute_jma_from(const std::vector<float>& close, int length,
                                    float phase, size_t start) {
    const size_t m = close.size();
    std::vector<float> jma(m, NAN);
    if (length <= 0 || start >= m) return jma;
    if (m - start < (size_t)length) return jma;     // 子序列不足一个周期

    // ── 静态常量（对应 Python 的 sum_length / ln / pr / length1 / pow1 / bet / beta）──
    const int  sum_length = 10;
    const float ln = 0.5f * (float)(length - 1);

    float pr;
    if (phase < -100.0f)     pr = 0.5f;
    else if (phase > 100.0f) pr = 2.5f;
    else                     pr = 1.5f + phase * 0.01f;

    float length1 = (ln > 0.0f)
        ? std::max(std::log(std::sqrt(ln)) / std::log(2.0f) + 2.0f, 0.0f)
        : 2.0f;
    float pow1    = std::max(length1 - 2.0f, 0.5f);
    float length2 = (ln > 0.0f) ? length1 * std::sqrt(ln) : 0.0f;
    float bet     = ((length2 + 1.0f) != 0.0f) ? length2 / (length2 + 1.0f) : 0.0f;
    float beta    = 0.45f * (float)(length - 1) / (0.45f * (float)(length - 1) + 2.0f);

    std::vector<float> volty(m, 0.0f);
    std::vector<float> v_sum(m, 0.0f);

    // ── 初始值 ──
    float kv = 0.0f, det0 = 0.0f, det1 = 0.0f, ma2 = 0.0f;
    float ma1, uBand, lBand;
    jma[start] = ma1 = uBand = lBand = close[start];

    const int s = (int)start;
    for (size_t k = start + 1; k < m; ++k) {
        const int i = (int)k;
        const float price = close[k];

        // ── 价格波动率 ──
        const float del1 = price - uBand;
        const float del2 = price - lBand;
        const float ad1 = std::fabs(del1);
        const float ad2 = std::fabs(del2);
        volty[k] = (ad1 != ad2) ? std::max(ad1, ad2) : 0.0f;

        // ── 相对波动率因子 ──
        v_sum[k] = v_sum[k - 1] + (volty[k] - volty[std::max(i - sum_length, s)]) / (float)sum_length;
        const int start_idx = std::max(i - 65, s);
        float avg_volty = 0.0f;
        for (int q = start_idx; q <= i; ++q) avg_volty += v_sum[q];
        avg_volty /= (float)(i - start_idx + 1);
        const float d_volty = (avg_volty == 0.0f) ? 0.0f : volty[k] / avg_volty;
        const float r_volty = std::max(1.0f, std::min(std::pow(length1, 1.0f / pow1), d_volty));

        // ── Jurik 波动率带 ──
        const float pow2 = std::pow(r_volty, pow1);
        kv = std::pow(bet, std::sqrt(pow2));
        uBand = (del1 > 0.0f) ? price : price - (kv * del1);
        lBand = (del2 < 0.0f) ? price : price - (kv * del2);

        // ── Jurik 动态因子（自适应 alpha）──
        const float power = std::pow(r_volty, pow1);
        const float alpha = std::pow(beta, power);

        // ── 第一阶段：自适应 EMA ──
        ma1 = ((1.0f - alpha) * price) + (alpha * ma1);

        // ── 第二阶段：Kalman 滤波 ──
        det0 = ((price - ma1) * (1.0f - beta)) + (beta * det0);
        ma2 = ma1 + pr * det0;

        // ── 第三阶段：Jurik 自适应滤波 ──
        det1 = ((ma2 - jma[k - 1]) * (1.0f - alpha) * (1.0f - alpha)) + (alpha * alpha * det1);
        jma[k] = jma[k - 1] + det1;
    }

    // **不遮蔽前 length-1 个值**。
    //   Python 侧末尾有 `jma[:_length - 1] = np.nan`，那只是把已经算好的值人为抹掉
    //   （递推从 jma[0] = close[0] 起每根都有值，属于"扩展窗口"语义）。
    //   与 sma / rolling_std 的预热处理保持一致：均线族指标不输出 NaN。
    return jma;
}

std::vector<float> compute_jma(const std::vector<float>& close, int length, float phase) {
    return compute_jma_from(close, length, phase, 0);
}
