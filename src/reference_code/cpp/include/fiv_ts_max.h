#pragma once
#include <vector>

// 时间序列的**滑动窗口最大值**。
//   x      : 时间序列（长度 n）
//   window : 窗口长度 p（<=0 返回全 NaN）
// 返回    : 与 x 等长；第 i 个元素 = max(x[i-p+1 .. i])。
//           **预热段（i < p-1）取"已有数据"的极值 max(x[0..i])，不输出 NaN**；
//           数据比窗口短（n < p）时整列都是这种扩展极值。
//
// 复杂度 O(n)（不是 O(n·p)）：分块前后缀（van Herk / Gil-Werman）。
//   把序列按 p 切块，块内分别算前缀极大 pre 与后缀极大 suf；
//   任意长度 p 的窗口最多跨两块，故 [i, i+p-1] 的 max = max(suf[i], pre[i+p-1])。
//   每根 K 线只参与 3 次比较，不重扫窗口，也不维护任何队列。
//   只做比较不累计，结果与逐窗扫描完全一致（无浮点差异）。
std::vector<float> fiv_ts_max(const std::vector<float>& x, int window);

// 严格版：预热段（i < p-1）为 NaN，等价 pandas rolling(window).max()。
// 仅在"必须复刻 pandas 的 min_periods=window 语义"时使用。
std::vector<float> fiv_ts_max_strict(const std::vector<float>& x, int window);
