#include "TdxDayLoader.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>

#include <windows.h>
#include "platform/fs_util.h"

namespace tdx_day {

namespace {

// .day 记录：8 个 uint32，共 32 字节（与参考实现 np.dtype(np.uint32).reshape(n,8) 一致）
constexpr size_t kRecordBytes = 32;
constexpr float  kPriceScale  = 0.01f;      // 价格以"分"存储
constexpr uint32_t kDateMin   = 19900101u;  // 对齐 tdx_source.py:188
constexpr uint32_t kDateMax   = 20991231u;

struct DayRecord {
    uint32_t date;
    uint32_t open;
    uint32_t high;
    uint32_t low;
    uint32_t close;
    float    amount;   // 成交额：float32（小端），单位"元"（通达信 .day 格式；实测 float 解读后 amount/(volume*close)≈1.0）
    uint32_t volume;   // 成交量：uint32，单位"股"
    uint32_t reserved;
};
static_assert(sizeof(DayRecord) == kRecordBytes, "DayRecord 必须与 .day 记录等长");

std::string ToLower(std::string text) {
    for (char& ch : text) {
        if (ch >= 'A' && ch <= 'Z') ch = (char)(ch - 'A' + 'a');
    }
    return text;
}

// 代码规范化：去点、转小写（对齐 _normalize_code）
std::string NormalizeCode(const std::string& code) {
    std::string out;
    for (char ch : code) {
        if (ch != '.') out.push_back(ch);
    }
    return ToLower(out);
}

std::string MarketOf(const std::string& code) {
    return code.size() >= 2 ? code.substr(0, 2) : std::string();
}

// 指数前缀（对齐 INDEX_PREFIXES，tdx_source.py:75）
const char* const kIndexPrefixSh[] = { "000", "999", "110", "950", "510",
                                       "512", "513", "515", "516", "517", "518" };
const char* const kIndexPrefixSz[] = { "399", "159", "150" };

bool HasAnyPrefix(const std::string& code, const char* const* prefixes, size_t count) {
    if (code.size() < 5) return false;
    const std::string body = code.substr(2, 3);
    for (size_t i = 0; i < count; ++i) {
        if (body == prefixes[i]) return true;
    }
    return false;
}

bool DirectoryExists(const std::string& path) {
    return plat::DirExists(path);
}

} // namespace

// 根目录校验（内部用，不对外暴露）
bool IsVipdocRoot(const std::string& root);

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

    const size_t count = raw.size() / kRecordBytes;      // 对齐 n = len(raw)//32
    KLineSeries bars;
    bars.reserve(count);

    for (size_t i = 0; i < count; ++i) {
        DayRecord record{};
        std::memcpy(&record, raw.data() + i * kRecordBytes, kRecordBytes);
        if (record.date < kDateMin || record.date > kDateMax) continue;   // 日期有效性

        Bar bar;
        bar.time   = (int64_t)record.date;               // YYYYMMDD
        bar.open   = (float)record.open  * kPriceScale;
        bar.high   = (float)record.high  * kPriceScale;
        bar.low    = (float)record.low   * kPriceScale;
        bar.close  = (float)record.close * kPriceScale;
        bar.volume = (double)record.volume;              // 股（指数为"手"，展示层负责换算）
        bar.amount = (double)record.amount;              // 元（amount 为 float32，memcpy 后直接是正确浮点值）
        bars.push_back(bar);
    }

    if (bars.empty()) return false;
    // 对齐参考实现的 .sort_index()：按日期升序（正常文件本就升序，
    // 但下载损坏可能乱序，故显式排序而不是跳过乱序行）
    std::sort(bars.begin(), bars.end(),
              [](const Bar& a, const Bar& b) { return a.time < b.time; });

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
    // 对齐 DEFAULT_ROOTS（tdx_source.py:62）：标准安装路径优先，其次 exe 同目录
    const char* const candidates[] = {
        "C:\\new_tdx64\\vipdoc",
        "C:\\new_tdx\\vipdoc",
        "D:\\new_tdx64\\vipdoc",
    };
    for (const char* candidate : candidates) {
        if (IsVipdocRoot(candidate)) {
            out_root = candidate;
            return true;
        }
    }

    // exe 同目录下的 vipdoc
    {
        wchar_t module_path[MAX_PATH]{};
        GetModuleFileNameW(nullptr, module_path, MAX_PATH);
        std::wstring wide(module_path);
        const size_t slash = wide.find_last_of(L"\\/");
        std::wstring dir = (slash == std::wstring::npos) ? L"." : wide.substr(0, slash);
        dir += L"\\vipdoc";
        char narrow[MAX_PATH]{};
        WideCharToMultiByte(CP_UTF8, 0, dir.c_str(), -1, narrow, MAX_PATH, nullptr, nullptr);
        if (IsVipdocRoot(narrow)) {
            out_root = narrow;
            return true;
        }
    }
    return false;
}

bool IsVipdocRoot(const std::string& root) {
    // 对齐 _is_vipdoc_root：含 sh/sz/bj 任一 lday 子目录即有效
    const char* const markets[] = { "sh", "sz", "bj" };
    for (const char* market : markets) {
        const std::string path = root + "\\" + market + "\\lday";
        if (DirectoryExists(path)) return true;
    }
    return false;
}

bool ResolveVipdocRoot(const std::string& dir_or_install, std::string& out_root) {
    if (IsVipdocRoot(dir_or_install)) { out_root = dir_or_install; return true; }
    const std::string sub = dir_or_install + "\\vipdoc";
    if (IsVipdocRoot(sub)) { out_root = sub; return true; }
    return false;
}

bool LoadByCode(const std::string& root, const std::string& code, KLineSeries& out) {
    const std::string normalized = NormalizeCode(code);
    const std::string market = MarketOf(normalized);
    if (market.empty()) return false;

    // 对齐 parse_day_file 的 fallback：先 <root>/<mkt>/lday/<code>.day，
    // 不存在再试 <root>/<mkt>/<code>.day
    const std::string primary = root + "\\" + market + "\\lday\\" + normalized + ".day";
    if (LoadDayFile(primary, out)) return true;

    const std::string fallback = root + "\\" + market + "\\" + normalized + ".day";
    return LoadDayFile(fallback, out);
}

std::vector<std::string> ListSymbols(const std::string& root, bool include_bj) {
    std::vector<std::string> markets = { "sh", "sz" };
    if (include_bj) markets.push_back("bj");

    std::set<std::string> symbols;     // 对齐 scan_stocks：按 code 排序
    for (const std::string& market : markets) {
        std::string dir = root + "\\" + market + "\\lday";
        if (!DirectoryExists(dir)) dir = root + "\\" + market;
        if (!DirectoryExists(dir)) continue;

        for (const std::string& name_with_ext : plat::ListFiles(dir, ".day")) {
            std::string name = name_with_ext;
            const size_t dot = name.rfind('.');
            if (dot != std::string::npos) name = name.substr(0, dot);
            if (!name.empty()) symbols.insert(ToLower(name));
        }
    }
    return std::vector<std::string>(symbols.begin(), symbols.end());
}

} // namespace tdx_day
