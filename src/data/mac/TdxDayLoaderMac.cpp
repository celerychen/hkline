#include "TdxDayLoader.h"
#include "platform/fs_util.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <set>

namespace tdx_day {
namespace {

constexpr size_t kRecordBytes = 32;
constexpr float kPriceScale = 0.01f;
constexpr uint32_t kDateMin = 19900101u;
constexpr uint32_t kDateMax = 20991231u;

struct DayRecord {
    uint32_t date;
    uint32_t open;
    uint32_t high;
    uint32_t low;
    uint32_t close;
    float amount;
    uint32_t volume;
    uint32_t reserved;
};
static_assert(sizeof(DayRecord) == kRecordBytes, "day record size");

std::string ToLower(std::string s) {
    for (char& ch : s) if (ch >= 'A' && ch <= 'Z') ch = (char)(ch - 'A' + 'a');
    return s;
}

std::string NormalizeCode(const std::string& code) {
    std::string out;
    for (char ch : code) if (ch != '.') out.push_back(ch);
    return ToLower(out);
}

std::string MarketOf(const std::string& code) {
    return code.size() >= 2 ? code.substr(0, 2) : std::string();
}

const char* const kIndexPrefixSh[] = { "000", "999", "110", "950", "510",
                                       "512", "513", "515", "516", "517", "518" };
const char* const kIndexPrefixSz[] = { "399", "159", "150" };

bool HasAnyPrefix(const std::string& code, const char* const* prefixes, size_t count) {
    if (code.size() < 5) return false;
    const std::string body = code.substr(2, 3);
    for (size_t i = 0; i < count; ++i) if (body == prefixes[i]) return true;
    return false;
}

std::string Join2(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (b.empty()) return a;
    if (a.back() == '/') return a + b;
    return a + "/" + b;
}

} // namespace

bool IsVipdocRoot(const std::string& root) {
    const char* const markets[] = { "sh", "sz", "bj" };
    for (const char* market : markets) {
        if (plat::DirExists(Join2(Join2(root, market), "lday"))) return true;
    }
    return false;
}

bool LoadDayFile(const std::string& file_path, KLineSeries& out) {
    std::ifstream stream(file_path, std::ios::binary);
    if (!stream.is_open()) return false;
    stream.seekg(0, std::ios::end);
    const std::streamoff file_size = stream.tellg();
    stream.seekg(0, std::ios::beg);
    if (file_size < (std::streamoff)kRecordBytes) return false;

    std::vector<char> raw((size_t)file_size);
    stream.read(raw.data(), file_size);
    if (!stream) return false;

    const size_t count = raw.size() / kRecordBytes;
    KLineSeries bars;
    bars.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        DayRecord record{};
        std::memcpy(&record, raw.data() + i * kRecordBytes, kRecordBytes);
        if (record.date < kDateMin || record.date > kDateMax) continue;
        Bar bar;
        bar.time = (int64_t)record.date;
        bar.open = (float)record.open * kPriceScale;
        bar.high = (float)record.high * kPriceScale;
        bar.low = (float)record.low * kPriceScale;
        bar.close = (float)record.close * kPriceScale;
        bar.volume = (double)record.volume;
        bar.amount = (double)record.amount;
        bars.push_back(bar);
    }
    if (bars.empty()) return false;
    std::sort(bars.begin(), bars.end(), [](const Bar& a, const Bar& b) { return a.time < b.time; });
    out.swap(bars);
    return true;
}

bool IsIndexCode(const std::string& code) {
    const std::string normalized = NormalizeCode(code);
    const std::string market = MarketOf(normalized);
    if (market == "sh") return HasAnyPrefix(normalized, kIndexPrefixSh,
                                            sizeof(kIndexPrefixSh) / sizeof(kIndexPrefixSh[0]));
    if (market == "sz") return HasAnyPrefix(normalized, kIndexPrefixSz,
                                            sizeof(kIndexPrefixSz) / sizeof(kIndexPrefixSz[0]));
    return false;
}

bool DetectVipdocRoot(std::string& out_root) {
    const char* const candidates[] = {
        "/Volumes/[C] Windows 11/new_tdx64/vipdoc",
        "/Volumes/[C] Windows 11/new_tdx/vipdoc",
        "./vipdoc",
        "../vipdoc",
    };
    for (const char* candidate : candidates) {
        if (IsVipdocRoot(candidate)) {
            out_root = candidate;
            return true;
        }
    }
    // Parallels / VMware 挂载盘名不固定（形如 "[C] Windows 11"），遍历 /Volumes 逐个试。
    for (const std::string& volume : plat::ListFiles("/Volumes", "")) {
        if (volume.empty() || volume == "Macintosh HD") continue;
        const std::string base = "/Volumes/" + volume;
        for (const char* tail : {"/new_tdx64/vipdoc", "/new_tdx/vipdoc", "/vipdoc"}) {
            const std::string candidate = base + tail;
            if (IsVipdocRoot(candidate)) {
                out_root = candidate;
                return true;
            }
        }
    }
    return false;
}

bool ResolveVipdocRoot(const std::string& dir_or_install, std::string& out_root) {
    if (IsVipdocRoot(dir_or_install)) { out_root = dir_or_install; return true; }
    const std::string sub = Join2(dir_or_install, "vipdoc");
    if (IsVipdocRoot(sub)) { out_root = sub; return true; }
    return false;
}

bool LoadByCode(const std::string& root, const std::string& code, KLineSeries& out) {
    const std::string normalized = NormalizeCode(code);
    const std::string market = MarketOf(normalized);
    if (market.empty()) return false;
    const std::string primary = Join2(Join2(Join2(root, market), "lday"), normalized + ".day");
    if (LoadDayFile(primary, out)) return true;
    const std::string fallback = Join2(Join2(root, market), normalized + ".day");
    return LoadDayFile(fallback, out);
}

std::vector<std::string> ListSymbols(const std::string& root, bool include_bj) {
    std::vector<std::string> markets = { "sh", "sz" };
    if (include_bj) markets.push_back("bj");
    std::set<std::string> symbols;
    for (const std::string& market : markets) {
        std::string dir = Join2(Join2(root, market), "lday");
        if (!plat::DirExists(dir)) dir = Join2(root, market);
        if (!plat::DirExists(dir)) continue;
        for (const std::string& name_ext : plat::ListFiles(dir, ".day")) {
            const size_t dot = name_ext.rfind('.');
            const std::string name = dot == std::string::npos ? name_ext : name_ext.substr(0, dot);
            if (!name.empty()) symbols.insert(ToLower(name));
        }
    }
    return std::vector<std::string>(symbols.begin(), symbols.end());
}

} // namespace tdx_day
