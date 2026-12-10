// 读 Python hqaiquant 已算好的 RPS 缓存（格式见 rps_series_cache.py）。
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

int FindN(const std::vector<int>& nlist, int n) {
    const auto it = std::find(nlist.begin(), nlist.end(), n);
    return it == nlist.end() ? -1 : (int)(it - nlist.begin());
}

std::string SubDir(const std::string& kind) {
    if (kind == "stock") return "stocks";
    if (kind == "industry_index") return "industries";
    if (kind == "concept_index") return "concepts";
    if (kind == "industry_group") return "stock_industry";
    if (kind == "concept_group") return "stock_concept";
    return "";
}

std::string FileName(const std::string& code) {
    // 缓存文件名用纯代码（sh600000.bin）或板块名（银行.bin）
    return code + ".bin";
}

}  // namespace

bool LoadSeries(const std::string& cache_dir, const std::string& kind,
                const std::string& code, int n, Series& out) {
    out = Series{};
    const std::string sub = SubDir(kind);
    if (sub.empty()) return false;
    std::ifstream in(cache_dir + "/" + sub + "/" + FileName(code), std::ios::binary);
    if (!in) return false;

    char magic[4]; uint32_t ver = 0, n_n = 0, n_rows = 0;
    in.read(magic, 4);
    in.read((char*)&ver, 4); in.read((char*)&n_n, 4); in.read((char*)&n_rows, 4);
    if (!in || std::memcmp(magic, "RPS1", 4) != 0) return false;

    std::vector<int32_t> nl, dates;
    if (!ReadVec(in, n_n, nl) || !ReadVec(in, n_rows, dates)) return false;
    std::vector<float> arr;
    if (!ReadVec(in, (size_t)n_n * n_rows, arr)) return false;

    const int ni = FindN(std::vector<int>(nl.begin(), nl.end()), n);
    if (ni < 0) return false;
    out.dates.assign(dates.begin(), dates.end());
    out.values.resize(n_rows);
    for (size_t r = 0; r < n_rows; ++r)
        out.values[r] = arr[r * n_n + (size_t)ni];
    out.ok = true;
    return true;
}

bool LoadGroup(const std::string& cache_dir, const std::string& kind,
               const std::string& group, const std::string& code, int n, Series& out) {
    out = Series{};
    const std::string sub = SubDir(kind);
    if (sub.empty()) return false;
    std::ifstream in(cache_dir + "/" + sub + "/" + FileName(group), std::ios::binary);
    if (!in) return false;

    char magic[4]; uint32_t ver = 0, n_n = 0, K = 0, D = 0;
    in.read(magic, 4);
    in.read((char*)&ver, 4); in.read((char*)&n_n, 4);
    in.read((char*)&K, 4); in.read((char*)&D, 4);
    if (!in || std::memcmp(magic, "GRP1", 4) != 0) return false;

    std::vector<int32_t> nl;
    if (!ReadVec(in, n_n, nl)) return false;
    std::vector<char> members_blob;
    if (!ReadVec(in, (size_t)K * 8, members_blob)) return false;
    std::vector<int32_t> dates;
    if (!ReadVec(in, D, dates)) return false;
    std::vector<float> arr;
    if (!ReadVec(in, (size_t)n_n * K * D, arr)) return false;

    int member = -1;
    for (uint32_t k = 0; k < K; ++k) {
        std::string m(members_blob.data() + (size_t)k * 8, 8);
        while (!m.empty() && m.back() == ' ') m.pop_back();
        if (m == code) { member = (int)k; break; }
    }
    const int ni = FindN(std::vector<int>(nl.begin(), nl.end()), n);
    if (member < 0 || ni < 0) return false;

    out.dates.assign(dates.begin(), dates.end());
    out.values.resize(D);
    // rps[d][k][n] -> 扁平下标 (d*K + k)*n_n + n
    for (uint32_t d = 0; d < D; ++d)
        out.values[d] = arr[((size_t)d * K + (size_t)member) * n_n + (size_t)ni];
    out.ok = true;
    return true;
}

}  // namespace rps_cache

namespace rps_cache {

bool SaveSeries(const std::string& cache_dir, const std::string& kind,
                const std::string& code, const std::vector<int>& dates,
                const std::vector<std::vector<float>>& values_by_n) {
    const std::string sub = SubDir(kind);
    if (sub.empty() || values_by_n.empty()) return false;
    const size_t n_rows = dates.size();
    const size_t n_n = values_by_n.size();
    if (n_n != (size_t)fivts_rps::kNCount) return false;

    std::vector<float> fv;
    fv.resize(n_rows * n_n);
    for (size_t r = 0; r < n_rows; ++r)
        for (size_t ni = 0; ni < n_n; ++ni)
            fv[r * n_n + ni] = values_by_n[ni][r];

    const std::string dir = cache_dir + "/" + sub;
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    const std::string path = dir + "/" + FileName(code);
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    const uint32_t ver = 1;
    out.write("RPS1", 4);
    out.write((const char*)&ver, 4);
    out.write((const char*)&n_n, 4);
    const uint32_t rows32 = (uint32_t)n_rows;
    out.write((const char*)&rows32, 4);
    std::vector<int32_t> nl(n_n);
    for (size_t i = 0; i < n_n; ++i) nl[i] = fivts_rps::kNList[i];
    out.write((const char*)nl.data(), (std::streamsize)(n_n * 4));
    std::vector<int32_t> ds(n_rows);
    for (size_t i = 0; i < n_rows; ++i) ds[i] = dates[i];
    out.write((const char*)ds.data(), (std::streamsize)(n_rows * 4));
    out.write((const char*)fv.data(), (std::streamsize)(fv.size() * 4));
    return out.good();
}

bool SaveGroup(const std::string& cache_dir, const std::string& kind,
               const std::string& group, const std::vector<std::string>& members,
               const std::vector<int>& dates,
               const std::vector<std::vector<std::vector<float>>>& values_by_n) {
    const std::string sub = SubDir(kind);
    if (sub.empty() || values_by_n.empty()) return false;
    const size_t n_n = values_by_n.size();
    const size_t K = members.size();
    const size_t D = dates.size();
    if (n_n != (size_t)fivts_rps::kNCount) return false;

    std::vector<float> fv;
    fv.resize(n_n * K * D);
    for (size_t ni = 0; ni < n_n; ++ni)
        for (size_t k = 0; k < K; ++k)
            for (size_t d = 0; d < D; ++d)
                fv[(ni * K + k) * D + d] = values_by_n[ni][k][d];

    const std::string dir = cache_dir + "/" + sub;
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    std::ofstream out(dir + "/" + FileName(group),
                      std::ios::binary | std::ios::trunc);
    if (!out) return false;
    const uint32_t ver = 1, k32 = (uint32_t)K, d32 = (uint32_t)D, nn32 = (uint32_t)n_n;
    out.write("GRP1", 4);
    out.write((const char*)&ver, 4);
    out.write((const char*)&nn32, 4);
    out.write((const char*)&k32, 4);
    out.write((const char*)&d32, 4);
    std::vector<int32_t> nl(n_n);
    for (size_t i = 0; i < n_n; ++i) nl[i] = fivts_rps::kNList[i];
    out.write((const char*)nl.data(), (std::streamsize)(n_n * 4));
    for (const auto& m : members) {
        char buf[8] = {};
        std::memcpy(buf, m.data(), std::min<size_t>(8, m.size()));
        out.write(buf, 8);
    }
    std::vector<int32_t> ds(D);
    for (size_t i = 0; i < D; ++i) ds[i] = dates[i];
    out.write((const char*)ds.data(), (std::streamsize)(D * 4));
    out.write((const char*)fv.data(), (std::streamsize)(fv.size() * 4));
    return out.good();
}

std::string CacheDir() {
    if (const char* p = std::getenv("KLINE_RPS_CACHE")) return p;
    if (const char* cwd = std::getenv("PWD")) {
        const std::string p = std::string(cwd) + "/database/rps_cache";
        std::error_code ec;
        if (std::filesystem::exists(p, ec)) return p;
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
