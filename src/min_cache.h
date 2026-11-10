#pragma once
// ============================================================
// min_cache：分钟数据"按需缓存"
//   * 只缓存**当前访问过的票**（不预加载、不做全市场缓存）
//   * 每个 (code) 的 1 分钟原始数据只解析一次；
//     每个 (code, period, adjust) 的合成+复权结果只算一次
//   * 失效判据 = 源 .lc1 的 (mtime, size)
//   * 进程内，程序退出即清空
// ============================================================
#include <cstdint>
#include <map>
#include <string>
#include <utility>

#include "KLineData.h"

namespace min_cache {

class MinStore {
public:
    // 取分钟 bars（已合成 + 已复权）。period∈{1,5,15,30,60}，adjust∈{0,1,2}。
    // 命中缓存且源未变 → 直接返回（不重解析/不重合成/不复权）。
    // 返回指向缓存内 bars 的指针；失败返回 nullptr。
    const KLineSeries* Get(const std::string& vipdoc_root, const std::string& code,
                           int period, int adjust);

    // ---- 统计（验证用）----
    int parse_count = 0;       // .lc1 解析次数
    int aggregate_count = 0;   // 1分→N分 合成次数
    int hit_count = 0;         // 缓存命中次数

private:
    struct Entry {
        KLineSeries bars;
        int64_t     src_mtime = 0;
        uint64_t    src_size  = 0;
    };
    std::map<std::string, KLineSeries> raw_;                        // code → 1分钟原始（未复权）
    std::map<std::string, std::pair<int64_t, uint64_t>> raw_stamp_; // code → (mtime,size)
    std::map<std::string, Entry> done_;                             // code|period|adjust → 结果
};

}  // namespace min_cache
