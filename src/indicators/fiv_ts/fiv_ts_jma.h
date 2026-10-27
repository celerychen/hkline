#pragma once
#include <cstddef>
#include <vector>

// JMA（Jurik 自适应均线）—— C++ 移植自 backend/core/indicators/jma.py::_calc_jma。
// 纯价格类指标：输入 close 为 float（遵循数据类型约定），内部全程以 float 计算，返回 float 序列。
//
// 无 NaN 版：不再遮蔽前 length-1 个值 —— 递推本身从 close[0] 起每根都有值，
// Python 末尾的 jma[:_length-1] = nan 只是把算好的值抹掉，去掉不影响任何数值。
// length < 1 或样本数不足时返回全 NaN（同 Python 的 m < _length 分支）。
std::vector<float> compute_jma(const std::vector<float>& close, int length, float phase);

// 从下标 start 起递推（等价于对 close[start..] 求 JMA 再写回原位置）。
// 用于"把递推滤波器的种子固定在指定历史点"——例如 MA_INVERSE 的平滑必须从
// Python 的有效起点开始递推，否则整条曲线会偏移。下标 < start 保持 NaN。
std::vector<float> compute_jma_from(const std::vector<float>& close, int length,
                                    float phase, size_t start);
