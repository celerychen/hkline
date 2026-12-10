#pragma once
// ============================================================
// RpsCache —— 本项目离线计算并落盘的 RPS 缓存读写
// ------------------------------------------------------------
// 数据由 RpsEngine 从通达信日线自行算好后写入，运行时只读，
// 不读取、不依赖 hqaiquant 的 Python 缓存。格式如下：
//   横截面 stocks/industries/concepts/<code>.bin：
//     头 16B : magic "RPS1" + version + n_n + n_rows
//     nlist  : n_n × int32
//     dates  : n_rows × int32（YYYYMMDD）
//     arr    : n_rows × n_n × float32，arr[row*n_n + ni] = 第 ni 档 RPS
//   组内 stock_industry/stock_concept/<group>.bin：
//     头 20B : magic "GRP1" + version + n_n + K + D
//     nlist  : n_n × int32；members : K × 8B；dates : D × int32
//     rps    : ni × K × D × float32
//
// 横截面文件一次读入全部档位，避免按 N 档重复打开同一文件。
// ============================================================
#include <string>
#include <vector>

namespace rps_cache {

struct Series {
    std::vector<int> dates;      // YYYYMMDD 升序
    std::vector<float> values;   // 单个 N 档，与 dates 等长
    bool ok = false;
};

// 一次打开横截面 .bin，读出日期轴与全部 N 档；by_n[ni] 对应 kNList[ni]。
// 失败返回 false，并将输出清空。
bool LoadSeriesAll(const std::string& cache_dir, const std::string& kind,
                   const std::string& code,
                   std::vector<int>& dates,
                   std::vector<std::vector<float>>& by_n);

// 组内缓存：group 为中文板块名，按 (code, n) 取一条序列。
bool LoadGroup(const std::string& cache_dir, const std::string& kind,
               const std::string& group, const std::string& code,
               int n, Series& out);

// 只读组文件的成员名单（不读 RPS 数组），用于按代码定位所属板块。
bool LoadGroupMembers(const std::string& cache_dir, const std::string& kind,
                      const std::string& group, std::vector<std::string>& members);

// 离线生成缓存时落盘：values_by_n[ni][date] / values_by_n[ni][member][date]。
bool SaveSeries(const std::string& cache_dir, const std::string& kind,
                const std::string& code, const std::vector<int>& dates,
                const std::vector<std::vector<float>>& values_by_n);
bool SaveGroup(const std::string& cache_dir, const std::string& kind,
               const std::string& group, const std::vector<std::string>& members,
               const std::vector<int>& dates,
               const std::vector<std::vector<std::vector<float>>>& values_by_n);

std::string CacheDir();

// kind -> 缓存子目录名，供上层校验文件覆盖情况。
std::string SubDir(const std::string& kind);

// meta 记录缓存覆盖到的最后交易日与序列条数。
struct Meta { int end_date = 0; int count = 0; };
bool ReadMeta(const std::string& cache_dir, Meta& out);
bool WriteMeta(const std::string& cache_dir, const Meta& m);

}  // namespace rps_cache
