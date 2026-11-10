#pragma once
// ============================================================
// min_line：通达信分钟线（.lc1）解析 + 1分→N分聚合
//   * 数据文件：<vipdoc>/<mkt>/minline/<code>.lc1（本机只提供 1 分钟）
//   * 记录格式：每条 32 字节（date u16 / time u16 / OHLC+amount 5×f32 / vol u32 / reserved u32）
//   * bar.time = YYYYMMDDHHMM（int64）；价格为原始价（未复权）
//   * 合成：按交易日分组、组内顺序每 K 根合成一根（K = target_min），规避午休断点
// 口径对齐参考实现 backend/core/tdx_source.py::aggregate_minute
// ============================================================
#include <string>

#include "KLineData.h"

namespace min_line {

// 解析 vipdoc 根下的 1 分钟数据；成功返回 true 并写入 out（按时间升序）
bool LoadLc1(const std::string& vipdoc_root, const std::string& code, KLineSeries& out);

// 1 分钟 → target_min 分钟（target_min ∈ {5,15,30,60}）；
// target_min<=1 时原样返回。
KLineSeries Aggregate1m(const KLineSeries& raw1m, int target_min);

}  // namespace min_line
