#pragma once
// ============================================================
// kline_agg：日线 → 周/月/季/年线 聚合（纯内存合成，不读任何周期文件）
// ------------------------------------------------------------
// 口径逐条对齐参考实现 reference_code/backend/core/kline_agg.py：
//   1) 周：按 ISO 周（周一~周日）分组，标签取组内「最后一个实际交易日」
//   2) 月/季/年：按自然月/自然季/自然年分组，标签同理取组内最后交易日
//   3) 聚合：open=首, high=max, low=min, close=末, volume/amount=Σ
//   4) 整周期无交易日 → 跳过，不产 bar
//   5) 复权顺序：先复权日线，再聚合（输入 daily 应为已复权日线）
// 数值：价格 float；volume/amount double（对齐 KLineData.h 的 Bar 规范）
// ============================================================
#include "KLineData.h"

namespace kline_agg {

enum class Period { Day = 0, Week = 1, Month = 2, Quarter = 3, Year = 4 };

// 日线 → 周期线。period==Day 时原样返回。输入应为已复权日线。
KLineSeries Aggregate(const KLineSeries& daily, Period period);

// 由周期按钮索引（AppState::kPeriodDay 起：4=日 5=周 6=月 7=季 8=年）
// 得到 Period；返回 false 表示该索引不是"日线及以上"（分钟线等，暂不支持）。
bool PeriodOfIndex(int period_index, Period& out);

}  // namespace kline_agg
