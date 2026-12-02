#pragma once
// ============================================================
// min_cache：分钟数据"按需缓存"
//   * 只缓存**当前访问过的票**（不预加载全市场）
//   * 每个 (code) 的 1 分钟原始数据只解析一次；
//     每个 (code, period, adjust) 的合成+复权结果只算一次
//   * 失效判据 = 分片归档 + 源 .lc1 的 (mtime, size) 双源戳
//   * 归档全历史 + lc1 增量读时拼接（归档不改写）
//   * 缓存最多保留 3 支票（按最近使用淘汰），防止浏览大量票撑大内存
//   * 进程内，程序退出即清空
// ============================================================
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "KLineData.h"

namespace min_cache {

class MinStore {
public:
    // 取分钟 bars（已合成 + 已复权）。period∈{1,5,15,30,60}，adjust∈{0,1,2}。
    // 归档分片存在 → 归档全历史 + lc1 中晚于归档最后一根的增量（读时拼接，归档不改写）；
    // 归档缺失 → 整票回退 lc1。命中缓存且双源未变 → 直接返回。
    // 返回指向缓存内 bars 的指针；失败返回 nullptr。
    const KLineSeries* Get(const std::string& vipdoc_root, const std::string& archive_root,
                           const std::string& code, int period, int adjust);

    // 预加载某票的原始 1 分钟到缓存（不生成合成/复权结果）。
    // 供换股后提前载入，使随后切到 1/5/15/30/60 分钟秒开。
    void Preload(const std::string& vipdoc_root, const std::string& archive_root,
                 const std::string& code);

    int cached_raw_count() const { return (int)raw_.size(); }   // 验证用

    // ---- 统计（验证用）----
    int parse_count = 0;       // 原始 1 分钟解析次数（归档 / lc1）
    int aggregate_count = 0;   // 1分→N分 合成次数
    int hit_count = 0;         // 缓存命中次数
    int tail_append_count = 0; // lc1 增量拼接发生次数

    struct Stamp {
        int64_t  mtime = 0;
        uint64_t size  = 0;
        bool operator==(const Stamp& o) const { return mtime == o.mtime && size == o.size; }
    };

private:
    struct Entry {
        KLineSeries bars;
        Stamp a_src;   // 归档分片戳（无归档时全 0）
        Stamp l_src;   // lc1 戳（无 lc1 时全 0）
    };
    bool StatStamps(const std::string& vipdoc_root, const std::string& archive_root,
                    const std::string& code, Stamp& a, Stamp& l) const;
    bool LoadRawInt(const std::string& vipdoc_root, const std::string& archive_root,
                    const std::string& code, const Stamp& a, const Stamp& l, KLineSeries& out);
    void TrimCache(const std::string& keep);

    std::map<std::string, KLineSeries> raw_;                        // code → 1分钟原始（未复权）
    std::map<std::string, std::pair<Stamp, Stamp>> raw_stamp_;      // code → (归档戳, lc1 戳)
    std::map<std::string, Entry> done_;                             // code|period|adjust → 结果
    std::vector<std::string> order_;                                // raw_ 的最近使用顺序（尾部最新）
};

}  // namespace min_cache