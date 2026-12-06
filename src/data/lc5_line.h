#pragma once

#include <string>

#include "KLineData.h"

namespace lc5_line {

// 读取通达信 5 分钟数据：<vipdoc>/<mkt>/fzline/<code>.lc5
// 32 字节/条：date(u16, days since 1900-01-01) / time(u16, minutes) /
// OHLC(f32) / amount(f32) / volume(u32) / reserved(u32)
bool LoadLc5(const std::string& vipdoc_root, const std::string& code, KLineSeries& out);

// 以 5 分钟 bar 为最小粒度向上合成 15/30/60 分钟。
// target_min 必须是 5 的整数倍；同一交易日内按连续 k 根分组。
KLineSeries Aggregate5m(const KLineSeries& raw5m, int target_min);

} // namespace lc5_line
