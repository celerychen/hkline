// 本项目离线 RPS 缓存的二进制读写，格式见 RpsCache.h。
#include "RpsCache.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <filesystem>

#include "fiv_ts_rps.h"

namespace rps_cache {
namespace {

template <typename T>
bool ReadVec(std::ifstream& in, size_t count, std::vector<T>& out) {
    out.resize(count);
    if (count == 0) return true;
    in.read((char*)out.data(), (std::streamsize)(count * sizeof(T)));
    return in.good();
}

int FindN(const std::vector<int32_t>& nlist, int n) {
    const auto it = std::find(nlist.begin(), nlist.end(), n);
    return it == nlist.end() ? -1 : (int)(it - nlist.begin());
}

// 横截面按纯代码命名（sh600000.bin），组内按板块名（银行.bin）。
std::string FileName(const std::string& name) {
    return name + ".bin";
}

}  // namespace

bool LoadSeriesAll(const std::string& cache_dir, const std::string& kind,
                   const std::string& code,
                   std::vector<int>& dates,
                   std::vector<std::vector<float>>& by_n) {
    dates.clear();
    by_n.clear();
    const std::string sub = SubDir(kind);
    if (sub.empty()) return false;

    std::ifstream in(cache_dir + "/" + sub + "/" + FileName(code), std::ios::binary);
    if (!in) return false;

    char magic[4];
    uint32_t version = 0, n_n = 0, n_rows = 0;
    in.read(magic, 4);
    in.read((char*)&version, 4);
    in.read((char*)&n_n, 4);
    in.read((char*)&n_rows, 4);
    if (!in || std::memcmp(magic, "RPS1", 4) != 0) return false;

    std::vector<int32_t> nlist, raw_dates;
    if (!ReadVec(in, n_n, nlist) || !ReadVec(in, n_rows, raw_dates)) return false;
    std::vector<float> arr;
    if (!ReadVec(in, (size_t)n_n * n_rows, arr)) return false;

    // 文件只打开一次、整块读入，再按档位拆列。
    std::vector<int> column_of(fivts_rps::kNCount, -1);
    for (int ni = 0; ni < fivts_rps::kNCount; ++ni) {
        const int idx = FindN(nlist, fivts_rps::kNList[ni]);
        if (idx >= 0) column_of[(size_t)ni] = idx;
    }
    dates.assign(raw_dates.begin(), raw_dates.end());
    by_n.resize(fivts_rps::kNCount);
    for (int ni = 0; ni < fivts_rps::kNCount; ++ni) {
        const int col = column_of[(size_t)ni];
        if (col < 0) continue;
        auto& values = by_n[(size_t)ni];
        values.resize(n_rows);
        for (size_t r = 0; r < n_rows; ++r)
            values[r] = arr[r * n_n + (size_t)col];
    }
    return true;
}

bool LoadGroupMembers(const std::string& cache_dir, const std::string& kind,
                      const std::string& group, std::vector<std::string>& members) {
    members.clear();
    const std::string sub = SubDir(kind);
    if (sub.empty()) return false;

    std::ifstream in(cache_dir + "/" + sub + "/" + FileName(group), std::ios::binary);
    if (!in) return false;

    char magic[4];
    uint32_t version = 0, n_n = 0, member_count = 0, day_count = 0;
    in.read(magic, 4);
    in.read((char*)&version, 4);
    in.read((char*)&n_n, 4);
    in.read((char*)&member_count, 4);
    in.read((char*)&day_count, 4);
    if (!in || std::memcmp(magic, "GRP1", 4) != 0) return false;

    std::vector<int32_t> nlist;
    if (!ReadVec(in, n_n, nlist)) return false;
    std::vector<char> raw(member_count * 8);
    in.read(raw.data(), (std::streamsize)raw.size());
    if (!in) return false;
    for (uint32_t k = 0; k < member_count; ++k) {
        std::string code(raw.data() + k * 8, 8);
        const size_t end = code.find(' ');
        if (end != std::string::npos) code.resize(end);
        if (!code.empty()) members.push_back(code);
    }
    return true;
}

bool LoadGroup(const std::string& cache_dir, const std::string& kind,
               const std::string& group, const std::string& code,
               int n, Series& out) {
    out = Series{};
    const std::string sub = SubDir(kind);
    if (sub.empty()) return false;
    std::ifstream in(cache_dir + "/" + sub + "/" + FileName(group), std::ios::binary);
    if (!in) return false;

    char magic[4];
    uint32_t version = 0, n_n = 0, member_count = 0, day_count = 0;
    in.read(magic, 4);
    in.read((char*)&version, 4);
    in.read((char*)&n_n, 4);
    in.read((char*)&member_count, 4);
    in.read((char*)&day_count, 4);
    if (!in || std::memcmp(magic, "GRP1", 4) != 0) return false;

    std::vector<int32_t> nlist;
    if (!ReadVec(in, n_n, nlist)) return false;
    std::vector<char> members_blob;
    if (!ReadVec(in, (size_t)member_count * 8, members_blob)) return false;
    std::vector<int32_t> raw_dates;
    if (!ReadVec(in, day_count, raw_dates)) return false;
    std::vector<float> arr;
    if (!ReadVec(in, (size_t)n_n * member_count * day_count, arr)) return false;

    int member = -1;
    for (uint32_t k = 0; k < member_count; ++k) {
        std::string name(members_blob.data() + (size_t)k * 8, 8);
        while (!name.empty() && name.back() == ' ') name.pop_back();
        if (name == code) { member = (int)k; break; }
    }
    const int ni = FindN(nlist, n);
    if (member < 0 || ni < 0) return false;

    out.dates.assign(raw_dates.begin(), raw_dates.end());
    out.values.resize(day_count);
    // rps[d][k][ni] 按 (d*member_count + k)*n_n + ni 展平。
    for (uint32_t d = 0; d < day_count; ++d)
        out.values[d] = arr[((size_t)d * member_count + (size_t)member) * n_n + (size_t)ni];
    out.ok = true;
    return true;
}

bool SaveSeries(const std::string& cache_dir, const std::string& kind,
                const std::string& code, const std::vector<int>& dates,
                const std::vector<std::vector<float>>& values_by_n) {
    const std::string sub = SubDir(kind);
    if (sub.empty() || values_by_n.empty()) return false;
    const size_t n_rows = dates.size();
    const size_t n_n = values_by_n.size();
    if (n_n != (size_t)fivts_rps::kNCount) return false;

    std::vector<float> flat;
    flat.resize(n_rows * n_n);
    for (size_t r = 0; r < n_rows; ++r)
        for (size_t ni = 0; ni < n_n; ++ni)
            flat[r * n_n + ni] = values_by_n[ni][r];

    const std::string dir = cache_dir + "/" + sub;
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    std::ofstream out(dir + "/" + FileName(code), std::ios::binary | std::ios::trunc);
    if (!out) return false;

    const uint32_t version = 1, rows32 = (uint32_t)n_rows, nn32 = (uint32_t)n_n;
    out.write("RPS1", 4);
    out.write((const char*)&version, 4);
    out.write((const char*)&nn32, 4);
    out.write((const char*)&rows32, 4);
    std::vector<int32_t> nlist(nn32);
    for (size_t i = 0; i < n_n; ++i) nlist[i] = fivts_rps::kNList[i];
    out.write((const char*)nlist.data(), (std::streamsize)(n_n * 4));
    std::vector<int32_t> raw_dates(n_rows);
    for (size_t i = 0; i < n_rows; ++i) raw_dates[i] = dates[i];
    out.write((const char*)raw_dates.data(), (std::streamsize)(n_rows * 4));
    out.write((const char*)flat.data(), (std::streamsize)(flat.size() * 4));
    return out.good();
}

bool SaveGroup(const std::string& cache_dir, const std::string& kind,
               const std::string& group, const std::vector<std::string>& members,
               const std::vector<int>& dates,
               const std::vector<std::vector<std::vector<float>>>& values_by_n) {
    const std::string sub = SubDir(kind);
    if (sub.empty() || values_by_n.empty()) return false;
    const size_t n_n = values_by_n.size();
    const size_t member_count = members.size();
    const size_t day_count = dates.size();
    if (n_n != (size_t)fivts_rps::kNCount) return false;

    // 与 Python rps_grouped_cache.py 及 LoadGroup 一致：rps[d][k][ni] 为 date-major。
    std::vector<float> flat;
    flat.resize(n_n * member_count * day_count);
    for (size_t d = 0; d < day_count; ++d)
        for (size_t k = 0; k < member_count; ++k)
            for (size_t ni = 0; ni < n_n; ++ni)
                flat[(d * member_count + k) * n_n + ni] = values_by_n[ni][k][d];

    const std::string dir = cache_dir + "/" + sub;
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    std::ofstream out(dir + "/" + FileName(group), std::ios::binary | std::ios::trunc);
    if (!out) return false;

    const uint32_t version = 1, nn32 = (uint32_t)n_n;
    const uint32_t k32 = (uint32_t)member_count, d32 = (uint32_t)day_count;
    out.write("GRP1", 4);
    out.write((const char*)&version, 4);
    out.write((const char*)&nn32, 4);
    out.write((const char*)&k32, 4);
    out.write((const char*)&d32, 4);
    std::vector<int32_t> nlist(nn32);
    for (size_t i = 0; i < n_n; ++i) nlist[i] = fivts_rps::kNList[i];
    out.write((const char*)nlist.data(), (std::streamsize)(n_n * 4));
    for (const auto& member : members) {
        char buf[8] = {};
        std::memcpy(buf, member.data(), std::min<size_t>(8, member.size()));
        out.write(buf, 8);
    }
    std::vector<int32_t> raw_dates(day_count);
    for (size_t i = 0; i < day_count; ++i) raw_dates[i] = dates[i];
    out.write((const char*)raw_dates.data(), (std::streamsize)(day_count * 4));
    out.write((const char*)flat.data(), (std::streamsize)(flat.size() * 4));
    return out.good();
}

std::string SubDir(const std::string& kind) {
    if (kind == "stock")           return "stocks";
    if (kind == "industry_index")  return "industries";
    if (kind == "concept_index")   return "concepts";
    if (kind == "industry_group")  return "stock_industry";
    if (kind == "concept_group")   return "stock_concept";
    return "";
}

std::string CacheDir() {
    if (const char* p = std::getenv("KLINE_RPS_CACHE")) return p;
    if (const char* cwd = std::getenv("PWD")) {
        const std::string dir = std::string(cwd) + "/database/rps_cache";
        std::error_code ec;
        if (std::filesystem::exists(dir, ec)) return dir;
    }
    return "database/rps_cache";
}

bool ReadMeta(const std::string& cache_dir, Meta& out) {
    std::ifstream in(cache_dir + "/_meta.txt");
    if (!in) return false;
    in >> out.end_date >> out.count;
    return in.good();
}

bool WriteMeta(const std::string& cache_dir, const Meta& m) {
    std::error_code ec;
    std::filesystem::create_directories(cache_dir, ec);
    std::ofstream out(cache_dir + "/_meta.txt", std::ios::trunc);
    if (!out) return false;
    out << m.end_date << " " << m.count << "\n";
    return out.good();
}

}  // namespace rps_cache
