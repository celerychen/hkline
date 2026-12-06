#pragma once
// ============================================================
// 通达信 vipdoc .day 日线读取（不复权原始价）
// ------------------------------------------------------------
// 口径逐条对齐参考代码 backend/core/tdx_source.py：
//   parse_day_file  (tdx_source.py:168)  —— 32 字节定长、日期区间、sort_index
//   scan_stocks     (tdx_source.py:204)  —— 标的扫描
//   INDEX_PREFIXES  (tdx_source.py:75)   —— 指数判定（指数无复权概念）
// 参考实现是权威规范，本文件不自行发挥。
// ============================================================
#include <string>
#include <vector>

#include "KLineData.h"

namespace tdx_day {

// 单文件解析：<root>/<mkt>/lday/<code>.day（不存在再回退 <root>/<mkt>/<code>.day）。
// 记录：date/open/high/low/close/amount/volume/reserved 共 8 个 4 字节字段，
// 价格以"分"存储（÷100 得元）；amount 为 float32（单位"元"，通达信 .day 格式），
// volume 为 uint32（单位"股"）。日期区间 19900101~20991231，按日期升序排序。
bool LoadDayFile(const std::string& file_path, KLineSeries& out);

// 根目录探测：C:\new_tdx64\vipdoc → <exe目录>/vipdoc（对齐 DEFAULT_ROOTS）。
// 校验：根目录下存在 sh/sz/bj 任一 lday 子目录（对齐 _is_vipdoc_root）。
bool DetectVipdocRoot(std::string& out_root);

// 根目录校验：<root>/<mkt>/lday 是否存在（sh/sz/bj 任一）。
bool IsVipdocRoot(const std::string& root);

// 解析"用户选择"的目录为标准 vipdoc 根：
//   若该目录本身是 vipdoc 根 → 用它；否则再看 `<所选>/vipdoc`。
// 都无效返回 false。
bool ResolveVipdocRoot(const std::string& dir_or_install, std::string& out_root);

// 按代码定位并加载（含目录结构 fallback）。code 形如 sh600000 / sh000001。
bool LoadByCode(const std::string& root, const std::string& code, KLineSeries& out);

// 扫描标的清单（对齐 scan_stocks，markets 默认 sh+sz，bj 需显式传入）。
std::vector<std::string> ListSymbols(const std::string& root, bool include_bj = false);

// 指数判定（对齐 INDEX_PREFIXES）：sh 000/999/110/950/510/512/513/515/516/517/518；
// sz 399/159/150。指数无复权概念，界面应隐藏复权切换。
bool IsIndexCode(const std::string& code);

} // namespace tdx_day
