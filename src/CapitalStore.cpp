#include "CapitalStore.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

#include <windows.h>

#include "Blowfish.h"

namespace capital_store {

namespace {

const char kPackMagic[8] = {'T', 'D', 'X', 'C', 'A', 'P', '0', '1'};

// gbbq 记录的过滤口径（实测校准，见文档 19_ §3.2）：
//   * category=1（除权除息）的四个 float 是"分红 / 配股价 / 送转比例 / --"，
//     **不含股本**，必须整类排除。注意实测 cat1 里有 55 条恰好满足下面的数值判据，
//     所以"只靠数值筛"会误收，这条类别排除不能省。
//   * 其余类别（2 送配 / 3 非流通股上市 / 5 股本变动 / 7 / 8 缩股 / 9 / 10 …）
//     统一用数值自洽判据过滤：流通>0、总股本>0、流通<=总股本。
//     实测这把 4/6/11/15 全部挡掉，而 cat7 的 18 条全部通过且与序列衔接
//     （f0 == 上条 f2、下条 f0 == 本条 f2），是真实股本变动，不能丢。
constexpr uint8_t kCategoryExRight = 1;   // 除权除息

struct RawStep {
    uint32_t date = 0;
    float    before_float = 0.f;
    float    before_total = 0.f;
    float    after_float = 0.f;
    float    after_total = 0.f;
};

struct State {
    std::string database_dir;
    std::string gbbq_path;

    std::unordered_map<uint64_t, ShareSeries> main_series;
    std::unordered_map<uint64_t, ShareSeries> extra_series;

    bool        initialized = false;
    bool        pack_loaded = false;
    bool        gbbq_available = false;
    bool        dirty = false;
    uint32_t    gbbq_size = 0;
    uint64_t    gbbq_mtime = 0;
    std::string status;

    Stats stats;
};

State& Store() {
    static State state;
    return state;
}

// symbol("sh600000") → key = (market<<32) | code
bool SymbolToKey(const std::string& symbol, uint64_t& key) {
    if (symbol.size() < 8) return false;
    uint8_t market = 0xFF;
    const char a = symbol[0];
    const char b = symbol[1];
    if (a == 's' && b == 'h')      market = 1;
    else if (a == 's' && b == 'z') market = 0;
    else if (a == 'b' && b == 'j') market = 2;
    else return false;

    uint32_t code = 0;
    for (size_t i = 2; i < 8; ++i) {
        const char ch = symbol[i];
        if (ch < '0' || ch > '9') return false;
        code = code * 10u + (uint32_t)(ch - '0');
    }
    key = ((uint64_t)market << 32) | (uint64_t)code;
    return true;
}

void KeyToMarketCode(uint64_t key, uint8_t& market, char code[6]) {
    market = (uint8_t)(key >> 32);
    uint32_t value = (uint32_t)(key & 0xFFFFFFFFu);
    for (int i = 5; i >= 0; --i) {
        code[i] = (char)('0' + (value % 10u));
        value /= 10u;
    }
}

bool ReadAllBytes(const std::string& path, std::vector<uint8_t>& out) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream.is_open()) return false;
    stream.seekg(0, std::ios::end);
    const std::streamoff size = stream.tellg();
    if (size <= 0) return false;
    stream.seekg(0, std::ios::beg);
    out.resize((size_t)size);
    stream.read(reinterpret_cast<char*>(out.data()), size);
    return (bool)stream;
}

// gbbq 的指纹：文件大小 + 最后写时间（100ns）。任何一个变了就认为源已更新。
bool QueryGbbqFingerprint(const std::string& path, uint32_t& size, uint64_t& mtime) {
    WIN32_FILE_ATTRIBUTE_DATA info{};
    if (!GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &info)) return false;
    if (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) return false;
    size = info.nFileSizeLow;
    mtime = ((uint64_t)info.ftLastWriteTime.dwHighDateTime << 32) |
            (uint64_t)info.ftLastWriteTime.dwLowDateTime;
    return size > 0;
}

// 把同一标的的记录整理成查表序列：
//   1) 按日期升序（同日保持文件顺序，同日取最后一条）
//   2) 去掉"值与上一条相同"的冗余步
//   3) 头部补 date=0 的 pre 记录（取首条记录的变更前股本）
ShareSeries BuildSeries(std::vector<RawStep>& raw) {
    ShareSeries series;
    if (raw.empty()) return series;

    std::stable_sort(raw.begin(), raw.end(),
                     [](const RawStep& a, const RawStep& b) { return a.date < b.date; });

    // 同日多条：文件顺序里靠后的那条生效
    std::vector<RawStep> deduped;
    deduped.reserve(raw.size());
    for (size_t i = 0; i < raw.size(); ++i) {
        const bool same_day_as_next = (i + 1 < raw.size()) && (raw[i + 1].date == raw[i].date);
        if (same_day_as_next) continue;
        deduped.push_back(raw[i]);
    }

    series.steps.reserve(deduped.size() + 1);
    for (const RawStep& step : deduped) {
        if (!series.steps.empty()) {
            const ShareStep& last = series.steps.back();
            if (last.float_shares_wan == step.after_float &&
                last.total_shares_wan == step.after_total) {
                continue;   // 值与上一条完全相同：不是真正的变化点
            }
        }
        ShareStep item;
        item.date = step.date;
        item.float_shares_wan = step.after_float;
        item.total_shares_wan = step.after_total;
        series.steps.push_back(item);
    }
    if (series.steps.empty()) return series;

    // pre 记录：首条记录的"变更前"值；f0/f1 为 0 时留 0（调用方按无数据处理）
    if (series.steps.front().date != 0) {
        ShareStep pre;
        pre.date = 0;
        pre.float_shares_wan = (deduped.front().before_float > 0.f) ? deduped.front().before_float : 0.f;
        pre.total_shares_wan = (deduped.front().before_total > 0.f) ? deduped.front().before_total : 0.f;
        if (pre.float_shares_wan == series.steps.front().float_shares_wan &&
            pre.total_shares_wan == series.steps.front().total_shares_wan) {
            // 变更前后一致，pre 没有意义，直接让首条记录兼任
            series.steps.front().date = 0;
        } else {
            series.steps.insert(series.steps.begin(), pre);
        }
    }
    return series;
}

}  // namespace

// ============================================================
// CRC-32
// ============================================================
uint32_t ComputeCrc32(const void* data, size_t bytes) {
    static uint32_t table[256];
    static bool built = false;
    if (!built) {
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t value = i;
            for (int bit = 0; bit < 8; ++bit) {
                value = (value & 1u) ? (0xEDB88320u ^ (value >> 1)) : (value >> 1);
            }
            table[i] = value;
        }
        built = true;
    }

    const uint8_t* cursor = static_cast<const uint8_t*>(data);
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < bytes; ++i) {
        crc = table[(crc ^ cursor[i]) & 0xFFu] ^ (crc >> 8);
    }
    return crc ^ 0xFFFFFFFFu;
}

// ============================================================
// pack 读写
// ============================================================
namespace {

bool ParsePackBytes(const std::vector<uint8_t>& raw,
                    std::unordered_map<uint64_t, ShareSeries>& target,
                    int& symbol_out, int& record_out,
                    bool& stamp_ok, uint32_t expect_size, uint64_t expect_mtime,
                    std::string& error) {
    if (raw.size() < kPackHeaderBytes) {
        error = "文件不足 64 字节";
        return false;
    }

    PackHeader header{};
    std::memcpy(&header, raw.data(), sizeof(header));
    if (std::memcmp(header.magic, kPackMagic, 8) != 0) {
        error = "magic 不匹配";
        return false;
    }
    if (header.version != kPackVersion) {
        error = "版本不匹配";
        return false;
    }
    if (header.index_offset != kPackHeaderBytes) {
        error = "index_offset 异常";
        return false;
    }
    // 空包必须视为无效：否则一次"解出 0 条"的坏构建会把指纹写进空包，
    // 之后每次启动都命中这个空包、永不重建（踩过：Blowfish 白化写反时）。
    if (header.symbol_count == 0 || header.record_count == 0) {
        error = "包为空";
        return false;
    }
    const uint64_t expect_body = (uint64_t)kPackHeaderBytes +
                                 (uint64_t)header.symbol_count * kPackIndexBytes;
    if (header.body_offset != expect_body) {
        error = "body_offset 与 symbol_count 不一致";
        return false;
    }
    const uint64_t expect_total = (uint64_t)header.body_offset +
                                  (uint64_t)header.record_count * sizeof(ShareStep);
    if (expect_total != (uint64_t)raw.size()) {
        error = "文件长度与记录数不一致";
        return false;
    }
    const uint32_t crc = ComputeCrc32(raw.data() + header.body_offset,
                                      (size_t)(raw.size() - header.body_offset));
    if (crc != header.body_crc32) {
        error = "crc32 校验失败";
        return false;
    }

    stamp_ok = (expect_size == 0 && expect_mtime == 0)
                   ? true
                   : (header.gbbq_size == expect_size && header.gbbq_mtime == expect_mtime);

    const PackIndexEntry* entries =
        reinterpret_cast<const PackIndexEntry*>(raw.data() + header.index_offset);
    const ShareStep* steps =
        reinterpret_cast<const ShareStep*>(raw.data() + header.body_offset);

    target.clear();
    target.reserve(header.symbol_count);
    for (uint32_t i = 0; i < header.symbol_count; ++i) {
        const PackIndexEntry& entry = entries[i];
        if ((uint64_t)entry.first + entry.count > header.record_count) {
            error = "索引越界";
            return false;
        }
        uint32_t code = 0;
        bool digits_ok = true;
        for (int k = 0; k < 6; ++k) {
            const char ch = entry.code[k];
            if (ch < '0' || ch > '9') { digits_ok = false; break; }
            code = code * 10u + (uint32_t)(ch - '0');
        }
        if (!digits_ok) {
            error = "索引里的代码非法";
            return false;
        }
        const uint64_t key = ((uint64_t)entry.market << 32) | (uint64_t)code;
        ShareSeries& series = target[key];
        series.steps.assign(steps + entry.first, steps + entry.first + entry.count);
    }

    symbol_out = (int)header.symbol_count;
    record_out = (int)header.record_count;
    return true;
}

}  // namespace

bool ReadPackFile(const std::string& path, std::string& error) {
    std::vector<uint8_t> raw;
    if (!ReadAllBytes(path, raw)) {
        error = "打不开文件";
        return false;
    }
    State& state = Store();
    int symbols = 0;
    int records = 0;
    bool stamp_ok = true;
    return ParsePackBytes(raw, state.main_series, symbols, records, stamp_ok,
                          state.gbbq_size, state.gbbq_mtime, error);
}

bool WritePackFile(const std::string& path, std::string& error) {
    State& state = Store();

    std::vector<uint64_t> keys;
    keys.reserve(state.main_series.size());
    uint32_t record_count = 0;
    for (const auto& item : state.main_series) {
        if (item.second.steps.empty()) continue;
        keys.push_back(item.first);
        record_count += (uint32_t)item.second.steps.size();
    }
    std::sort(keys.begin(), keys.end());

    const uint32_t symbol_count = (uint32_t)keys.size();
    const uint32_t body_offset = (uint32_t)(kPackHeaderBytes + (uint64_t)symbol_count * kPackIndexBytes);
    const size_t total_bytes = (size_t)body_offset + (size_t)record_count * sizeof(ShareStep);

    std::vector<uint8_t> raw(total_bytes, 0);
    PackHeader header{};
    std::memcpy(header.magic, kPackMagic, 8);
    header.version = kPackVersion;
    header.symbol_count = symbol_count;
    header.record_count = record_count;
    header.gbbq_size = state.gbbq_size;
    header.gbbq_mtime = state.gbbq_mtime;
    header.index_offset = (uint32_t)kPackHeaderBytes;
    header.body_offset = body_offset;
    header.flags = 0;
    std::memcpy(raw.data(), &header, sizeof(header));

    PackIndexEntry* entries = reinterpret_cast<PackIndexEntry*>(raw.data() + kPackHeaderBytes);
    ShareStep* steps = reinterpret_cast<ShareStep*>(raw.data() + body_offset);

    uint32_t cursor = 0;
    for (uint32_t i = 0; i < symbol_count; ++i) {
        const ShareSeries& series = state.main_series[keys[i]];
        PackIndexEntry& entry = entries[i];
        KeyToMarketCode(keys[i], entry.market, entry.code);
        entry.reserved = 0;
        entry.first = cursor;
        entry.count = (uint32_t)series.steps.size();
        std::memcpy(steps + cursor, series.steps.data(),
                    series.steps.size() * sizeof(ShareStep));
        cursor += entry.count;
    }

    const uint32_t crc = ComputeCrc32(raw.data() + body_offset, raw.size() - body_offset);
    reinterpret_cast<PackHeader*>(raw.data())->body_crc32 = crc;

    const std::string tmp_path = path + ".tmp";
    {
        std::ofstream stream(tmp_path, std::ios::binary | std::ios::trunc);
        if (!stream.is_open()) {
            error = "无法创建临时文件";
            return false;
        }
        stream.write(reinterpret_cast<const char*>(raw.data()), (std::streamsize)raw.size());
        if (!stream) {
            error = "写入临时文件失败";
            return false;
        }
    }
    if (!MoveFileExA(tmp_path.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileA(tmp_path.c_str());
        error = "原子替换失败";
        return false;
    }
    return true;
}

// ============================================================
// gbbq 解析
// ============================================================
bool RebuildFromGbbq(GbbqParseReport* report) {
    State& state = Store();
    GbbqParseReport local;
    local.category_histogram.assign(32, 0);

    if (state.gbbq_path.empty()) {
        local.error = "未配置 gbbq 路径";
        if (report) *report = local;
        return false;
    }

    std::vector<uint8_t> raw;
    if (!ReadAllBytes(state.gbbq_path, raw)) {
        local.error = "打不开 gbbq";
        if (report) *report = local;
        return false;
    }
    if (raw.size() < 4) {
        local.error = "gbbq 文件头不足 4 字节";
        if (report) *report = local;
        return false;
    }

    uint32_t declared = 0;
    std::memcpy(&declared, raw.data(), 4);
    if ((uint64_t)raw.size() - 4 != (uint64_t)declared * 29) {
        local.error = "文件长度校验失败：(size-4) != n*29";
        if (report) *report = local;
        return false;
    }
    local.total_records = (int)declared;

    blowfish::Cipher cipher(blowfish::kTdxGbbqKey, 12);
    std::unordered_map<uint64_t, std::vector<RawStep>> collected;
    collected.reserve(8192);

    uint8_t record[29];
    for (uint32_t index = 0; index < declared; ++index) {
        std::memcpy(record, raw.data() + 4 + (size_t)index * 29, 29);
        // 每条 29 字节里只有前 24 字节加密
        for (int block = 0; block < 3; ++block) {
            blowfish::DecryptBytes(cipher, record + block * 8);
        }

        const uint8_t market = record[0];
        if (market > 2) { local.bad_code_records++; continue; }

        uint32_t code_value = 0;
        bool digits_ok = true;
        for (int k = 1; k <= 6; ++k) {
            const uint8_t ch = record[k];
            if (ch < '0' || ch > '9') { digits_ok = false; break; }
            code_value = code_value * 10u + (uint32_t)(ch - '0');
        }
        if (!digits_ok) { local.bad_code_records++; continue; }

        uint32_t date = 0;
        std::memcpy(&date, record + 8, 4);
        if (date < 19900101u || date > 21000101u) { local.bad_code_records++; continue; }

        const uint8_t category = record[12];
        if (category < local.category_histogram.size()) local.category_histogram[category]++;
        if (category == kCategoryExRight) continue;   // 除权除息不含股本

        float fields[4];
        std::memcpy(fields, record + 13, 16);

        // 自洽判据：流通 > 0、总股本 > 0、流通 <= 总股本。
        // 顺带把 category 4/6/11/15（语义不是股本四元组）以及 cat5 里
        // "只有总股本、流通为 0" 的 IPO 登记记录（294 条）挡掉。
        if (!(fields[2] > 0.f && fields[3] > 0.f && fields[2] <= fields[3] * 1.0001f)) {
            local.bad_value_records++;
            continue;
        }

        RawStep step;
        step.date = date;
        step.before_float = fields[0];
        step.before_total = fields[1];
        step.after_float = fields[2];
        step.after_total = fields[3];
        const uint64_t key = ((uint64_t)market << 32) | (uint64_t)code_value;
        collected[key].push_back(step);
        local.accepted_records++;
    }

    state.main_series.clear();
    state.main_series.reserve(collected.size());
    for (auto& item : collected) {
        ShareSeries series = BuildSeries(item.second);
        if (series.steps.empty()) continue;
        state.main_series.emplace(item.first, std::move(series));
    }
    local.symbol_count = (int)state.main_series.size();

    // 重建后指纹取当前 gbbq 的实际值
    QueryGbbqFingerprint(state.gbbq_path, state.gbbq_size, state.gbbq_mtime);
    state.dirty = true;
    state.stats.pack_rebuilt = true;

    if (report) *report = local;
    return true;
}

// ============================================================
// 生命周期
// ============================================================
void Initialize(const std::string& database_dir, const std::string& gbbq_path) {
    State& state = Store();
    state.database_dir = database_dir;
    state.gbbq_path = gbbq_path;
    state.initialized = true;
    state.pack_loaded = false;
    state.dirty = false;
    state.main_series.clear();
    state.extra_series.clear();
    state.stats = Stats{};

    uint32_t gbbq_size = 0;
    uint64_t gbbq_mtime = 0;
    state.gbbq_available = QueryGbbqFingerprint(gbbq_path, gbbq_size, gbbq_mtime);
    state.gbbq_size = gbbq_size;
    state.gbbq_mtime = gbbq_mtime;
    state.stats.gbbq_available = state.gbbq_available;

    // 1) 补录包（baostock 产出）：不参与指纹判断
    if (!database_dir.empty()) {
        const std::string extra_path = database_dir + "\\capital_extra.bin";
        std::vector<uint8_t> raw;
        if (ReadAllBytes(extra_path, raw)) {
            int symbols = 0;
            int records = 0;
            bool stamp_ok = true;
            std::string error;
            if (ParsePackBytes(raw, state.extra_series, symbols, records, stamp_ok, 0, 0, error)) {
                state.stats.extra_symbols = symbols;
                state.stats.extra_records = records;
            } else {
                state.extra_series.clear();
                state.status += "补录包损坏(" + error + ")。";
            }
        }
    }

    // 2) 主包：先按指纹读；不匹配或读失败则立刻重建
    if (!database_dir.empty()) {
        const std::string pack_path = database_dir + "\\capital.bin";
        std::vector<uint8_t> raw;
        if (ReadAllBytes(pack_path, raw)) {
            int symbols = 0;
            int records = 0;
            bool stamp_ok = false;
            std::string error;
            if (ParsePackBytes(raw, state.main_series, symbols, records, stamp_ok,
                               state.gbbq_size, state.gbbq_mtime, error)) {
                if (stamp_ok) {
                    state.pack_loaded = true;
                    state.stats.pack_symbols = symbols;
                    state.stats.pack_records = records;
                    state.dirty = false;
                } else {
                    state.status += "gbbq 已更新，重建主包。";
                }
            } else {
                state.main_series.clear();
                state.status += "主包损坏(" + error + ")，重建。";
            }
        }

        if (!state.pack_loaded && state.gbbq_available) {
            GbbqParseReport report;
            if (RebuildFromGbbq(&report)) {
                state.stats.pack_symbols = report.symbol_count;
                state.stats.pack_records = report.accepted_records;
                std::string error;
                if (!WritePackFile(pack_path, error)) {
                    state.status += "主包写盘失败(" + error + ")。";
                } else {
                    state.dirty = false;
                    state.pack_loaded = true;
                }
            } else {
                state.status += "gbbq 解析失败(" + report.error + ")。";
            }
        }
    }

    state.stats.pack_loaded = state.pack_loaded;
    if (state.status.empty()) {
        char buffer[160];
        std::snprintf(buffer, sizeof(buffer), "主包 %d 只 / %d 条，补录 %d 只",
                      state.stats.pack_symbols, state.stats.pack_records,
                      state.stats.extra_symbols);
        state.status = buffer;
    }
    state.stats.message = state.status;
}

bool IsReady() {
    const State& state = Store();
    return state.initialized && (!state.main_series.empty() || !state.extra_series.empty());
}

const std::string& StatusMessage() {
    return Store().status;
}

const Stats& GetStats() {
    return Store().stats;
}

// ============================================================
// 查询
// ============================================================
const ShareSeries* Find(const std::string& symbol) {
    uint64_t key = 0;
    if (!SymbolToKey(symbol, key)) return nullptr;
    const State& state = Store();
    auto hit = state.main_series.find(key);
    if (hit != state.main_series.end()) return &hit->second;
    auto extra = state.extra_series.find(key);
    if (extra != state.extra_series.end()) return &extra->second;
    return nullptr;
}

void FillShares(const std::string& symbol,
                const std::vector<int64_t>& bar_days,
                std::vector<float>& out_float_shares_wan) {
    out_float_shares_wan.assign(bar_days.size(), 0.f);

    const ShareSeries* series = Find(symbol);
    if (series == nullptr || series->steps.empty()) return;

    const std::vector<ShareStep>& steps = series->steps;
    size_t cursor = 0;
    for (size_t i = 0; i < bar_days.size(); ++i) {
        const uint32_t day = (uint32_t)bar_days[i];
        while (cursor + 1 < steps.size() && steps[cursor + 1].date <= day) ++cursor;
        out_float_shares_wan[i] = steps[cursor].float_shares_wan;
    }
}

bool FlushIfDirty() {
    State& state = Store();
    if (!state.dirty) return true;
    if (state.database_dir.empty() || state.main_series.empty()) return false;

    CreateDirectoryA(state.database_dir.c_str(), nullptr);
    std::string error;
    if (!WritePackFile(state.database_dir + "\\capital.bin", error)) return false;
    state.dirty = false;
    return true;
}

std::string GbbqPathFromVipdoc(const std::string& vipdoc_root) {
    if (vipdoc_root.empty()) return std::string();
    std::string root = vipdoc_root;
    while (!root.empty() && (root.back() == '\\' || root.back() == '/')) root.pop_back();
    const size_t slash = root.find_last_of("\\/");
    if (slash == std::string::npos) return std::string();
    return root.substr(0, slash) + "\\T0002\\hq_cache\\gbbq";
}

}  // namespace capital_store
