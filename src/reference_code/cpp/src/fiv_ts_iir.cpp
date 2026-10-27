#include "fiv_ts_iir.h"
#include <algorithm>
#include <cmath>
#include <vector>

// 移植 scipy.signal.lfilter（transposed direct form II，2 阶）。
// 滤波器：b=[b0,b1,b2], a=[1,a1,a2]（a[0]=1 已归一化）。
// 状态方程（scipy 实现）：
//   y[m]   = b0*x[m] + z0
//   z0_new = b1*x[m] + z1 - a1*y[m]
//   z1_new = b2*x[m]       - a2*y[m]      (末状态无 z2 项)
//
// 并行化思路（本文件的核心改动）：
//   IIR 沿时间是**串行递归**（y[m] 依赖 y[m-1]），单条滤波器无法向量化。
//   但指标同时要算 5~6 个周期 —— 这些滤波器共用同一输入 x[m]、彼此完全独立，
//   于是把「周期」当作 SIMD 的 lane 维度：把 b0/b1/b2/a1/a2/z0/z1 都做成定长数组，
//   逐根 K 线时内层循环对 lane 做同一套运算。这样：
//     1) 内层没有 loop-carried 依赖 -> 编译器可直接发射 SIMD 指令；
//     2) 6~8 条递归链交错执行 -> 递归延迟被并行度摊掉（IIR 的瓶颈本就是 latency）。

namespace {

// lane 数：8。double 在 NEON 上是 2 lane、AVX 上 4 lane，8 正好喂满两条向量指令，
// 且 6 个周期能落在同一组 lane 里，不足的 lane 用 0 系数 + 0 状态填充（y 恒为 0，不影响真实 lane）。
constexpr int kLanes = 8;
// 输出按 K 线分块：临时缓冲 256*8*4B = 8KB，留在 L1；分块不影响递归状态（状态跨块保留）。
constexpr int kBarChunk = 256;

// 由 alpha/beta 生成 2 阶低通系数（与 iir.py 一致）
inline void iir_coeffs(float alpha, float beta,
                       float& b0, float& b1, float& b2,
                       float& a1, float& a2) {
    const float k = 1.0f - alpha / 2.0f - (alpha * beta) / 2.0f;
    b0 = 1.0f - k * k;
    b1 = -2.0f * (1.0f - alpha) + 2.0f * k * k;
    b2 = (1.0f - alpha) * (1.0f - alpha) - k * k;
    a1 = -2.0f * (1.0f - alpha);
    a2 = (1.0f - alpha) * (1.0f - alpha);
}

// 稳态初值（单位阶跃，对应 scipy 的 lfilter_zi 闭式）
inline void iir_zi(float b0, float b1, float b2, float a1, float a2,
                   float& zi0, float& zi1) {
    const float denom = 1.0f + a1 + a2;
    zi0 = (b1 + b2 - b0 * (a1 + a2)) / denom;
    zi1 = b2 - a2 * b0 - a2 * zi0;
}

}  // namespace

std::vector<std::vector<float>> compute_iir_multi(const std::vector<float>& close,
                                                  const std::vector<float>& alphas,
                                                  float beta) {
    const size_t n = close.size();
    const int np = (int)alphas.size();
    std::vector<std::vector<float>> out((size_t)std::max(np, 0));
    if (np <= 0) return out;
    for (int k = 0; k < np; ++k) out[(size_t)k].assign(n, 0.f);
    if (n == 0) return out;

    const float b = beta;
    const float x0 = close[0];
    alignas(64) float ytmp[(size_t)kBarChunk * kLanes];

    for (int pbase = 0; pbase < np; pbase += kLanes) {
        const int cnt = std::min(kLanes, np - pbase);

        // ── lane 化系数与状态（递归本体：全程 float32）──
        alignas(32) float b0[kLanes], b1[kLanes], b2[kLanes];
        alignas(32) float a1[kLanes], a2[kLanes];
        alignas(32) float z0[kLanes], z1[kLanes];
        for (int k = 0; k < kLanes; ++k) {
            if (k < cnt) {
                float cb0, cb1, cb2, ca1, ca2, zi0, zi1;
                iir_coeffs(alphas[(size_t)(pbase + k)], b, cb0, cb1, cb2, ca1, ca2);
                iir_zi(cb0, cb1, cb2, ca1, ca2, zi0, zi1);
                b0[k] = cb0; b1[k] = cb1; b2[k] = cb2;
                a1[k] = ca1; a2[k] = ca2;
                z0[k] = zi0 * x0;
                z1[k] = zi1 * x0;
            } else {                       // 填充 lane：全 0 -> 输出恒 0
                b0[k] = b1[k] = b2[k] = a1[k] = a2[k] = 0.f;
                z0[k] = z1[k] = 0.f;
            }
        }

        // ── 逐根 K 线推进所有 lane（内层可向量化）──
        for (size_t base = 0; base < n; base += (size_t)kBarChunk) {
            const size_t end = std::min(n, base + (size_t)kBarChunk);
            for (size_t i = base; i < end; ++i) {
                const float xv = close[i];
                float* dst = ytmp + (i - base) * kLanes;
                for (int k = 0; k < kLanes; ++k) {
                    const float yi = b0[k] * xv + z0[k];
                    const float t0 = b1[k] * xv + z1[k] - a1[k] * yi;
                    const float t1 = b2[k] * xv - a2[k] * yi;
                    z0[k] = t0;
                    z1[k] = t1;
                    dst[k] = yi;
                }
            }
            // 分块转置：bar-major -> 每周期一列
            const size_t m = end - base;
            for (int k = 0; k < cnt; ++k) {
                float* dst = out[(size_t)(pbase + k)].data() + base;
                const float* src = ytmp + k;
                for (size_t t = 0; t < m; ++t) dst[t] = src[t * kLanes];
            }
        }
    }

    // Python: filtered_data[0] = data[0]
    const float first = close[0];
    for (int k = 0; k < np; ++k) out[(size_t)k][0] = first;
    return out;
}

std::vector<float> compute_iir(const std::vector<float>& close, float alpha, float beta) {
    std::vector<std::vector<float>> r = compute_iir_multi(close, {alpha}, beta);
    return r.empty() ? std::vector<float>() : r[0];
}
