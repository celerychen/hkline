#pragma once
// ============================================================
// RpsCache.h —— 直接读取 hqaiquant 已算好的 RPS 二进制缓存
// ------------------------------------------------------------
// Python 缓存格式（backend/core/rps_series_cache.py / rps_grouped_cache.py）：
//   横截面（stocks/industries/concepts/*.bin）：
//     头 16B: magic "RPS1" + version + n_n + n_rows
//     nlist: n_n × int32
//     dates: n_rows × int32 (YYYYMMDD)
//     arr:   n_rows × n_n × float32
//   组内（stock_industry/stock_concept/*.bin）：
//     头 20B: magic "GRP1" + version + n_n + K + D
//     nlist: n_n × int32；members: K × 8B；dates: D × int32
//     rps:   D × K × n_n × float32
//
// 读 5282 个文件约 1.7 秒（本地磁盘），远快于从 vipdoc 重算的 74 秒。
// ============================================================
#include <string>
#include <vector>

namespace rps_cache {

struct Series {
    std::vector<int> dates;
    std::vector<float> values;   // 单个 N 档，与 dates 等长
    bool ok = false;
};

// cache_dir = .../tdx_cache/rps_daily
// kind: stock / industry_index / concept_index
bool LoadSeries(const std::string& cache_dir, const std::string& kind,
                const std::string& code, int n, Series& out);

// kind: industry_group / concept_group；group 为中文板块名
bool LoadGroup(const std::string& cache_dir, const std::string& kind,
               const std::string& group, const std::string& code, int n, Series& out);

// 写入横截面缓存（本项目自己算完后落盘）：values_by_n[ni][date]
bool SaveSeries(const std::string& cache_dir, const std::string& kind,
                const std::string& code, const std::vector<int>& dates,
                const std::vector<std::vector<float>>& values_by_n);

// 写入组内缓存：members 成员代码，values_by_n[ni][member][date]
bool SaveGroup(const std::string& cache_dir, const std::string& kind,
               const std::string& group, const std::vector<std::string>& members,
               const std::vector<int>& dates,
               const std::vector<std::vector<std::vector<float>>>& values_by_n);

// 缓存目录（本项目 database/rps_cache，环境变量可覆盖）
std::string CacheDir();

// 读写 meta：记录缓存覆盖到的最后交易日与标的数
struct Meta { int end_date = 0; int count = 0; };
bool ReadMeta(const std::string& cache_dir, Meta& out);
bool WriteMeta(const std::string& cache_dir, const Meta& m);

}  // namespace rps_cache
