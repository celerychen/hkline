#pragma once
// ============================================================
// min_parquet：从"按票分片"的 1 分钟归档读取历史分钟线
//   * 归档目录（archive_root）= 1min_by_symbol，含 index.txt + shard_NNN.parquet
//   * index.txt：首行 shard_size，随后每行一个升序 symbol（如 600000.XSHG）
//   * 分片内按 (symbol, ts) 排序；按 code 二分查 rank → shard_id → 分片文件，
//     行组 symbol 统计裁剪 + 精确过滤，只读该票数据
//   * 统一口径：每日 09:30 集合竞价折进 09:31（全 OHLC），每日 240 根；
//     通达信原生 240 根（无 09:30）折为 no-op
//   * bar.time = YYYYMMDDHHMM（int64，北京墙钟）；价格未复权
//   * 实现用 Arrow C++（C++20），本头文件保持 C++17 兼容（不暴露 Arrow 类型）
// ============================================================
#include <cstdint>
#include <string>

#include "KLineData.h"

namespace min_parquet {

// 读取 code（如 sh600000）的全部 1 分钟历史，统一折 240，按时间升序写入 out。
// archive_root 为空、code 不在归档、或读取失败 → 返回 false。
bool LoadArchiveMinute(const std::string& archive_root, const std::string& code,
                       KLineSeries& out);

// 该 code 对应分片文件的 (mtime, size)，供 min_cache 做缓存失效判据。
bool ArchiveSourceStamp(const std::string& archive_root, const std::string& code,
                        int64_t& mtime, uint64_t& size);

}  // namespace min_parquet