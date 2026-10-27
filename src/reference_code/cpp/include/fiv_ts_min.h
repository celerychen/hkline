#pragma once
#include <vector>

// 时间序列的**滑动窗口最小值**。
//   x      : 时间序列（长度 n）
//   window : 窗口长度 p（<=0 返回全 NaN）
// 返回    : 与 x 等长；第 i 个元素 = min(x[i-p+1 .. i])。
//           **预热段（i < p-1）取"已有数据"的极值 min(x[0..i])，不输出 NaN**；
//           数据比窗口短（n < p）时整列都是这种扩展极值。
//
// 与 fiv_ts_max 同一套分块前后缀算法（van Herk / Gil-Werman），O(n)，不用队列。
std::vector<float> fiv_ts_min(const std::vector<float>& x, int window);

// 严格版：预热段（i < p-1）为 NaN，等价 pandas rolling(window).min()。
std::vector<float> fiv_ts_min_strict(const std::vector<float>& x, int window);
