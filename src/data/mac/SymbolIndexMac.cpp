#include "SymbolIndex.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <set>
#include <unordered_map>

#include "platform/fs_util.h"

namespace symbol_index {
namespace {

constexpr size_t kTnfHeaderBytes = 50;
constexpr size_t kTnfRecordBytes = 360;
constexpr size_t kOffsetCode     = 0;
constexpr size_t kOffsetName     = 31;
constexpr size_t kOffsetAbbrev   = 329;
constexpr size_t kNameFieldBytes = 32;
constexpr size_t kAbbrevFieldBytes = 12;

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
std::unordered_map<std::string, std::wstring> g_name_map;

std::wstring AsciiToWide(const char* text, size_t length) {
    std::wstring out;
    out.reserve(length);
    for (size_t i = 0; i < length; ++i) out.push_back((wchar_t)(unsigned char)text[i]);
    return out;
}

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
        entry.code = market_prefix + code;
        entry.name = plat::GbkToWide(name_bytes.data(), (int)name_bytes.size());
        const std::string abbrev = ReadFixedAscii(record, kOffsetAbbrev, kAbbrevFieldBytes);
        entry.abbrev = AsciiToWide(abbrev.data(), abbrev.size());
        g_entries.push_back(std::move(entry));
        ++added;
    }
    return added;
}

std::string Join2(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (b.empty()) return a;
    if (a.back() == '/') return a + b;
    return a + "/" + b;
}

} // namespace

int Load(const std::string& install_root, size_t max_entries) {
    g_entries.clear();
    g_loaded = false;

    std::string cache_dir;
    // 优先用调用方解析好的安装根（与行情数据同一套探测结果）：
    // Parallels 挂载盘名不固定，硬编码 "[C] Windows 11" 会在盘名变化时整个键盘精灵没有候选。
    if (!install_root.empty()) {
        std::string root = install_root;
        const size_t slash = root.find_last_of('/');
        if (slash != std::string::npos && slash > 0) {
            const std::string tail = root.substr(slash + 1);
            // 传进来的是 vipdoc 目录时取其上一级（T0002/hq_cache 与 vipdoc 同级）
            if (tail == "vipdoc" || tail == "VipDoc" || tail == "VIPDOC")
                root = root.substr(0, slash);
        }
        const std::string candidate = Join2(Join2(root, "T0002"), "hq_cache");
        if (plat::DirExists(candidate)) cache_dir = candidate;
    }
    if (cache_dir.empty()) {
        const char* const roots[] = {
            "/Volumes/[C] Windows 11/new_tdx64",
            "/Volumes/[C] Windows 11/new_tdx",
            "./new_tdx64",
            ".",
        };
        for (const char* root : roots) {
            const std::string candidate = Join2(Join2(root, "T0002"), "hq_cache");
            if (plat::DirExists(candidate)) {
                cache_dir = candidate;
                break;
            }
        }
    }
    if (cache_dir.empty()) {
        // 挂载盘名不固定（形如 "[C] Windows 11"）：遍历 /Volumes 逐个试
        for (const std::string& volume : plat::ListFiles("/Volumes", "")) {
            if (volume.empty() || volume == "Macintosh HD") continue;
            const std::string base = Join2("/Volumes", volume);
            for (const char* tail : { "/new_tdx64", "/new_tdx" }) {
                const std::string candidate =
                    Join2(Join2(base + tail, "T0002"), "hq_cache");
                if (plat::DirExists(candidate)) { cache_dir = candidate; break; }
            }
            if (!cache_dir.empty()) break;
        }
    }
    if (cache_dir.empty()) return 0;

    int total = 0;
    total += LoadTnf(Join2(cache_dir, "shs.tnf"), "sh");
    total += LoadTnf(Join2(cache_dir, "szs.tnf"), "sz");
    total += LoadTnf(Join2(cache_dir, "bjs.tnf"), "bj");
    if (total == 0) return 0;

    std::sort(g_entries.begin(), g_entries.end(),
              [](const SymbolEntry& a, const SymbolEntry& b) { return a.code < b.code; });
    if (max_entries > 0 && g_entries.size() > max_entries) g_entries.resize(max_entries);
    g_loaded = true;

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
        ranked.push_back({(int)i, rank});
        if (limit > 0 && (int)ranked.size() >= limit * 8) break;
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
    if (!g_loaded) return {};
    auto it = g_name_map.find(code);
    return it == g_name_map.end() ? std::wstring() : it->second;
}

} // namespace symbol_index
