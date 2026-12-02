#pragma once
// ============================================================
// 复权因子存储（数据层）：读取 baostock 口径的 adjust_factors.json，
// 对 K 线 bars 就地应用前/后复权。
// ------------------------------------------------------------
// 口径严格对齐参考后端 backend/core/tdx_source.py::apply_adjustment：
//   * 因子为"累计调整因子"（非单事件），idx = upper_bound(date)-1 取 <=bar.date 的因子
//   * 前复权价 = 原始价 × fore ；后复权价 = 原始价 × back
//   * 只调整 open/high/low/close 四价，成交量/成交额不动
//   * 索引（sh000/999、sz399/159…）无复权概念，调用方负责跳过
// JSON 解析用第三方库 nlohmann/json（src/nlohmann/json.hpp，header-only 多文件版），不自写。
// ============================================================
#include <string>
#include <vector>

#include "KLineData.h"   // KLineSeries, Bar

namespace adjust_factor_store {

// 单条复权因子（按 date 升序）
struct Factor {
    int   date = 0;     // 除权日 YYYYMMDD
    float fore = 1.f;   // 前复权累计因子
    float back = 1.f;   // 后复权累计因子
};

// 加载 adjust_factors.json（stocks[code].factors[{date,fore,back}]）。
// 文件缺失/解析失败 -> Ready()==false，ApplyAdjustment 自动跳过（退化为不复权）。
void Init(const std::string& json_path);
bool Ready();

// 查某代码的因子表（按 date 升序）；无该代码或不复权返回 nullptr。
const std::vector<Factor>* GetFactors(const std::string& code);

// 对 bars 就地应用复权：仅调整 open/high/low/close 四价（对齐 apply_adjustment）。
// mode: 0=不复权 1=前复权 2=后复权。
// 返回是否真正发生了价格调整（命中因子且 mode!=0）。
bool ApplyAdjustment(KLineSeries& bars, int mode, const std::string& code);

}  // namespace adjust_factor_store
