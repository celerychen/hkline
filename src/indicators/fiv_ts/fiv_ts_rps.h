#pragma once
// ============================================================
// fiv_ts_rps.h —— RPS（横截面百分位排名）纯计算内核
// ------------------------------------------------------------
// 口径对齐 Python hqaiquant/backend/core/{return_cache,rps_rank}.py：
//   1) ret_N = close[t] / close[t-N] - 1（按交易日，非日历日；前 N 根 NaN）
//   2) RPS = 当日该宇宙全部标的 ret_N 的百分位排名 ×100
//      method="average"（相同值取平均名次），NaN 不占名次、不进分母
//
// 与本项目其它指标不同：RPS 是横截面指标，单个标的算不出来，
// 必须先由全市场数据层构造 M[date][symbol]，再逐日排名。
// ============================================================
#include <vector>

namespace fivts_rps {

// N 档（与 Python return_cache.N_LIST 完全一致）
extern const int kNList[];
extern const int kNCount;

// 由一条收盘价序列算 N 日涨幅矩阵，返回形状 (rows, kNCount)：
// 第 i 行第 k 列 = close[i] / close[i - N_k] - 1，前 N_k 根为 NaN。
// 空输入或历史不足时返回空矩阵 / 全 NaN 列。
std::vector<std::vector<double>> ComputeReturns(const std::vector<float>& closes);

// 逐行横截面 average 百分位 ×100。输入 M[date][symbol]（NaN=该标的当日无数据），
// 返回同形状矩阵；每行独立排名，NaN 格保持 NaN。
// pandas: pd.DataFrame(M).rank(axis=1, pct=True, method="average") * 100
// 单有效值行：pandas 给 100.0（1/1），这里保持一致。
std::vector<std::vector<float>> RankRowsPct(const std::vector<std::vector<double>>& M);

}  // namespace fivts_rps
