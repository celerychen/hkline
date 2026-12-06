#include "SymbolIndex.h"

#include <algorithm>
#include "platform/fs_util.h"
#include <cstring>
#include <fstream>
#include <set>
#include <unordered_map>

#include <windows.h>

namespace symbol_index {

namespace {

constexpr size_t   kTnfHeaderBytes = 50;
constexpr size_t   kTnfRecordBytes = 360;
constexpr size_t   kOffsetCode     = 0;
constexpr size_t   kOffsetName     = 31;
constexpr size_t   kOffsetAbbrev   = 329;
constexpr size_t   kNameFieldBytes = 32;
constexpr size_t   kAbbrevFieldBytes = 12;

// 查询串是否全是数字（决定要不要走「纯数字代码」匹配分支）
bool IsAllDigits(const std::wstring& text) {
    if (text.empty()) return false;
    for (wchar_t ch : text) {
        if (ch < L'0' || ch > L'9') return false;
    }
    return true;
}

std::vector<SymbolEntry> g_entries;
bool g_loaded = false;
// 代码 -> 中文名 的快速查表（每帧取名字用，O(1) 不扫全表）
std::unordered_map<std::string, std::wstring> g_name_map;

std::wstring GbkToWide(const char* text, size_t length) {
    return plat::GbkToWide(text, (int)length);
}

std::wstring AsciiToWide(const char* text, size_t length) {
    std::wstring out;
    out.reserve(length);
    for (size_t i = 0; i < length; ++i) out.push_back((wchar_t)(unsigned char)text[i]);
    return out;
}

// 取以 \0 结尾（或填满定长字段）的字符串
std::string ReadFixedAscii(const char* record, size_t offset, size_t field_bytes) {
    std::string out;
    for (size_t i = 0; i < field_bytes; ++i) {
        const char ch = record[offset + i];
        if (ch == '\0') break;
        out.push_back(ch);
    }
    return out;
}

int LoadTnf(const std::string& path, const std::string& market_prefix) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream.is_open()) return 0;

    stream.seekg(0, std::ios::end);
    const std::streamoff file_size = stream.tellg();
    stream.seekg(0, std::ios::beg);
    if (file_size <= (std::streamoff)kTnfHeaderBytes) return 0;

    std::vector<char> raw((size_t)file_size);
    stream.read(raw.data(), file_size);
    if (!stream) return 0;

    const size_t count = (raw.size() - kTnfHeaderBytes) / kTnfRecordBytes;
    int added = 0;
    for (size_t i = 0; i < count; ++i) {
        const char* record = raw.data() + kTnfHeaderBytes + i * kTnfRecordBytes;
        const std::string code = ReadFixedAscii(record, kOffsetCode, 6);
        if (code.size() != 6) continue;
        bool all_digits = true;
        for (char ch : code) {
            if (ch < '0' || ch > '9') { all_digits = false; break; }
        }
        if (!all_digits || code == "000000") continue;

        std::string name_bytes;
        for (size_t k = 0; k < kNameFieldBytes; ++k) {
            const char ch = record[kOffsetName + k];
            if (ch == '\0') break;
            name_bytes.push_back(ch);
        }
        if (name_bytes.empty()) continue;

        SymbolEntry entry;
        entry.code   = market_prefix + code;
        entry.name   = GbkToWide(name_bytes.data(), name_bytes.size());
        entry.abbrev = AsciiToWide(ReadFixedAscii(record, kOffsetAbbrev, kAbbrevFieldBytes).c_str(),
                                   ReadFixedAscii(record, kOffsetAbbrev, kAbbrevFieldBytes).size());
        g_entries.push_back(std::move(entry));
        ++added;
    }
    return added;
}

} // namespace

int Load(const std::string& install_root, size_t max_entries) {
    g_entries.clear();
    g_loaded = false;

    std::string cache_dir;
    // 优先用调用方解析好的安装根（与行情数据同一套探测结果），传空再退回内置候选
    if (!install_root.empty()) {
        std::string root = install_root;
        const size_t slash = root.find_last_of("/\\");
        if (slash != std::string::npos && slash > 0) {
            const std::string tail = root.substr(slash + 1);
            // 传进来的是 vipdoc 目录时取其上一级（T0002/hq_cache 与 vipdoc 同级）
            if (tail == "vipdoc" || tail == "VipDoc" || tail == "VIPDOC")
                root = root.substr(0, slash);
        }
        const std::string candidate = root + "/T0002/hq_cache";
        if (plat::DirExists(candidate)) cache_dir = candidate;
    }
    if (cache_dir.empty()) {
        const char* const roots[] = { "C:\\new_tdx64", "C:\\new_tdx", "D:\\new_tdx64" };
        for (const char* root : roots) {
            const std::string candidate = std::string(root) + "\\T0002\\hq_cache";
            if (plat::DirExists(candidate)) {
                cache_dir = candidate;
                break;
            }
        }
    }
    if (cache_dir.empty()) return 0;

    int total = 0;
    total += LoadTnf(cache_dir + "\\shs.tnf", "sh");
    total += LoadTnf(cache_dir + "\\szs.tnf", "sz");
    total += LoadTnf(cache_dir + "\\bjs.tnf", "bj");

    if (total == 0) return 0;
    std::sort(g_entries.begin(), g_entries.end(),
              [](const SymbolEntry& a, const SymbolEntry& b) { return a.code < b.code; });
    if (max_entries > 0 && g_entries.size() > max_entries) g_entries.resize(max_entries);
    g_loaded = true;

    // 构建代码 -> 中文名 快速查表（含股票与指数）
    g_name_map.clear();
    g_name_map.reserve(g_entries.size());
    for (const SymbolEntry& entry : g_entries) g_name_map[entry.code] = entry.name;

    return (int)g_entries.size();
}

bool IsLoaded() { return g_loaded; }
const std::vector<SymbolEntry>& Entries() { return g_entries; }

void RestrictTo(const std::vector<std::string>& available_codes) {
    if (!g_loaded) return;
    const std::set<std::string> allowed(available_codes.begin(), available_codes.end());
    std::vector<SymbolEntry> kept;
    kept.reserve(g_entries.size());
    for (const SymbolEntry& entry : g_entries) {
        if (allowed.count(entry.code) != 0) kept.push_back(entry);
    }
    g_entries.swap(kept);
    // 同步重建代码 -> 中文名 查表（RestrictTo 之后表已变）
    g_name_map.clear();
    g_name_map.reserve(g_entries.size());
    for (const SymbolEntry& entry : g_entries) g_name_map[entry.code] = entry.name;
}

std::vector<int> Search(const std::wstring& query, int limit) {
    std::vector<int> hits;
    if (!g_loaded || query.empty()) return hits;

    std::wstring upper = query;
    for (wchar_t& ch : upper) {
        if (ch >= L'a' && ch <= L'z') ch = (wchar_t)(ch - L'a' + L'A');
    }

    // 优先级：① 拼音缩写前缀 ② 代码前缀 ③ 中文名子串
    struct Ranked { int index; int rank; };
    std::vector<Ranked> ranked;
    for (size_t i = 0; i < g_entries.size(); ++i) {
        const SymbolEntry& entry = g_entries[i];
        int rank = -1;
        if (entry.abbrev.size() >= upper.size() &&
            entry.abbrev.compare(0, upper.size(), upper) == 0) {
            rank = 0;                                   // ① 拼音缩写前缀
        } else {
            std::wstring wide_code(entry.code.begin(), entry.code.end());
            for (wchar_t& ch : wide_code) {
                if (ch >= L'a' && ch <= L'z') ch = (wchar_t)(ch - L'a' + L'A');
            }
            // 代码匹配必须同时支持「带市场前缀的完整代码」和「纯数字代码段」：
            // 敲 600000 要能直接命中 sh600000，否则纯代码永远匹配不上（SH 前缀挡住了）。
            const bool digits_only = IsAllDigits(upper);
            const std::wstring numeric =
                (wide_code.size() > 2) ? wide_code.substr(2) : wide_code;
            if (upper == wide_code) {
                rank = 0;                               // ② 完整代码精确
            } else if (digits_only && numeric == upper) {
                rank = 0;                               // ③ 纯数字代码精确
            } else if (wide_code.size() >= upper.size() &&
                       wide_code.compare(0, upper.size(), upper) == 0) {
                rank = 1;                               // ④ 完整代码前缀
            } else if (digits_only && numeric.size() >= upper.size() &&
                       numeric.compare(0, upper.size(), upper) == 0) {
                rank = 1;                               // ⑤ 纯数字代码前缀
            } else if (entry.name.find(upper) != std::wstring::npos) {
                rank = 2;                               // ⑥ 中文名子串
            }
        }
        if (rank < 0) continue;
        ranked.push_back({ (int)i, rank });
        if (limit > 0 && (int)ranked.size() >= limit * 8) break;   // 粗筛上限
    }

    std::stable_sort(ranked.begin(), ranked.end(),
                     [](const Ranked& a, const Ranked& b) { return a.rank < b.rank; });
    for (const Ranked& item : ranked) {
        hits.push_back(item.index);
        if (limit > 0 && (int)hits.size() >= limit) break;
    }
    return hits;
}

std::wstring NameOf(const std::string& code) {
    if (!g_loaded) return std::wstring();
    auto it = g_name_map.find(code);
    if (it != g_name_map.end()) return it->second;
    return std::wstring();
}

} // namespace symbol_index
