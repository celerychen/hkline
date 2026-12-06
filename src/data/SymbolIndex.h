#pragma once
// ============================================================
// 标的索引：代码 + 中文名 + 拼音缩写（供键盘精灵用）
// ------------------------------------------------------------
// 数据来源：通达信自己的 <安装目录>/T0002/hq_cache/{shs,szs,bjs}.tnf
//   文件头 50 字节 + 360 字节定长记录：
//     +0    6B  ASCII 代码（如 "600000"）
//     +31   ~32B GBK 名称（如 "浦发银行"）
//     +329  ~12B ASCII 拼音缩写（如 "PFYH"）
// 这张表就是通达信键盘精灵自己查的表，比外部拼音库更权威
// （参考代码 backend 侧用 pypinyin 生成缩写，C++ 无该依赖，故直接读通达信现成结果）。
// ============================================================
#include <string>
#include <vector>

namespace symbol_index {

struct SymbolEntry {
    std::string  code;    // 带市场前缀，如 sh600000
    std::wstring name;    // 中文名
    std::wstring abbrev;  // 拼音缩写（大写，如 PFYH）
};

// 从通达信安装目录载入标的表 <安装根>/T0002/hq_cache/*.tnf。
// install_root 传 vipdoc 目录或安装根都可以（内部会取 vipdoc 的上一级）；
// 传空则回退到内置的常见安装路径。成功返回条目数。
// 载入失败返回 0（键盘精灵降级为只匹配指标）。
int Load(const std::string& install_root, size_t max_entries = 0);

bool IsLoaded();
const std::vector<SymbolEntry>& Entries();

// 只保留在 vipdoc 里真实存在 .day 的标的（选中后打不开就很尴尬）
void RestrictTo(const std::vector<std::string>& available_codes);

// 按查询串匹配：代码前缀 / 拼音缩写前缀 / 中文名子串。
// 返回 Entries() 里的下标，最多 limit 条；按"缩写前缀 > 代码前缀 > 名称"的优先级排序。
std::vector<int> Search(const std::wstring& query, int limit = 40);

// 按代码精确取中文名（股票 / 指数都用同一张表，如 sh000001=上证指数）。
// 找不到（表未加载或代码不在表中）返回空串，调用方据此降级为只显示代码。
std::wstring NameOf(const std::string& code);

} // namespace symbol_index
