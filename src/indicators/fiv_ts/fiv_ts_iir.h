#pragma once
#include <vector>

// IIR（2 阶低通滤波均线）—— C++ 移植，不依赖 scipy。
// 数据类型（用户规则）：纯价格指标，**输入/输出/内部全 float32**——系数推导、稳态初值、
//   递归状态（z0/z1）、输出一律 float，内部不出现 double。
//   实测：系数用 float 反而更贴近基准（max_rel 5.46e-5 → 2.07e-5），double 无收益。
// 算法对应 scipy.signal.lfilter + lfilter_zi（转置直接 II 型 + 稳态初值闭式）。

// 单周期版（保留：便于逐指标验证与外部单路调用）。
std::vector<float> compute_iir(const std::vector<float>& close, float alpha, float beta);

// 多周期并行版（SIMD 友好）：
//   把各周期的滤波器放进同一组 lane（数组按 lane 组织，状态 b0/b1/b2/a1/a2/z0/z1 都是定长数组），
//   逐根 K 线时内层循环对各 lane 做**互不相关**的同一套运算 —— 没有 loop-carried 依赖，
//   编译器可直接把它向量化成 SIMD 指令（NEON 的 fmla.2d / SSE-AVX 的 mul+add）。
//   相比"每个周期各跑一遍完整递归"，还额外获得 6~8 路指令级并行，用来摊掉 IIR 的递归延迟。
// 返回：out[i] 为第 i 个 alpha 对应的滤波输出，长度与 close 相同。
std::vector<std::vector<float>> compute_iir_multi(const std::vector<float>& close,
                                                  const std::vector<float>& alphas,
                                                  float beta);
