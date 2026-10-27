#pragma once
#include <string>
#include <vector>

// MA_INVERSE（均线偏离标准化分位）—— C++ 移植自 backend/core/indicators/ma_inverse.py。
// 纯价格类指标：输入 close 为 float（遵循数据类型约定），序列内部全程以 float 计算；
// 唯「标准正态 CDF」用 <cmath> 的 std::erf 替代 scipy.stats.norm.cdf：
//     cdf(x) = 0.5 * (1 + erf(x / sqrt(2)))
//
// 支持取值：
//   ma_type : MA / EMA / JMA（IIR / ONE_EURO 需另行链接其指标源文件，本移植未包含）
//   dist    : GAUSS / LOGGAUSS / NONPARAM
//   smooth  : JMA / NONE
//
// ma_inverse_quantile: 返回分位序列 q∈[0,1]（**无 NaN**：预热段用扩展窗口）；ma_out 回传所用均线。
//   q_start（可选出参）：Python 语义下 q 的**首个有效下标** = 均线 lookback + (M-1)。
//   平滑是递推滤波，种子必须固定在这一点，否则整条曲线会相对基准偏移。
std::vector<float> ma_inverse_quantile(const std::vector<float>& close,
                                       const std::string& ma_type,
                                       int N, int M,
                                       float beta, float phase,
                                       const std::string& dist,
                                       std::vector<float>& ma_out,
                                       size_t* q_start = nullptr);

// 对 q 做因果平滑并裁剪到 [0,1]。
//   seed_from：正式段的递推种子下标（即 Python 的 q 首个有效点）；
//              该点之前用同一滤波器从 0 独立递推一遍填空，保证 seed_from 起的值与基准一致。
std::vector<float> smooth_quantile(const std::vector<float>& q,
                                   const std::string& smooth,
                                   int N, float beta, float phase,
                                   size_t seed_from = 0);
