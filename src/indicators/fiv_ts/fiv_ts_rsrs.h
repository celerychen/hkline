#pragma once
#include <vector>

// RSRS（阻力支撑相对强度）—— 纯价格指标，输入 O/H/L/C 为 float，内部全程 float。
// 语义与 Python rsrs.py + ts_regression.py 完全一致：
//   1) 对 N 日滚动窗口做最小二乘回归 high = alpha + beta * low，取斜率 beta（前 N-1 个为 NaN）；
//   2) beta_r2 = beta * r2（右偏斜率，r2 为回归决定系数，clip 到 [0,1]）；
//   3) zscore  = beta 的 M 日标准化 Z-Score，采用 pandas rolling(M, min_periods=1) 语义：
//      窗口按行取 M 根，NaN 不计入样本；ddof=1（有效样本 < 2 时为 NaN），std==0 置 NaN。
// Python 端为 float32 出口（窗口内求和按 float32 顺序累加），本实现保持同样精度特征。
//
// 复杂度：O(n·N + n)
//   * 回归段（N=18）：每根 K 线重扫 N 个点 —— **不能**改成 O(1) 增量/前缀和。
//     窗口内 5 个和必须按 float32 顺序累加才能与 numba 基准对齐；改用 double 前缀和
//     虽然"更准"，但在真实样本上 beta 会偏 1.88e-2（相对 1.5%），远超比对容差，
//     因为 numer/denom 存在 1e3 量级抵消，float32 与 double 的差异被同倍放大。
//     实测该段仅 0.014us/根（占优化后总耗时的 ~40%），不值得为此牺牲可验证性。
//   * 标准化段（M 日）：已改为 O(1)/根滑窗（进出各一次），M=600 时 1.11us/根 -> 0.02us/根；
//     20 万根对拍"每窗重算"参照实现 max_abs=0（逐位相同、无累加漂移）。
struct RsrsResult {
    std::vector<float> beta;     // 原始斜率
    std::vector<float> beta_r2;  // 右偏斜率 = beta * r2
    std::vector<float> zscore;   // M 日标准化分数
};

RsrsResult compute_rsrs(const std::vector<float>& low,
                        const std::vector<float>& high,
                        int N,
                        int M);
