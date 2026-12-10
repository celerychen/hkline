#pragma once
// ============================================================
// MarketUpScore —— 全市场每日「上涨得分比例」情绪指标
// ------------------------------------------------------------
// 口径对齐 Python hqaiquant/backend/core/market_upscore.py（MSC1 v3）：
//   逐票后复权 1 日收益 pct%（ret1 = close[t]/close[t-1]-1，×100），
//   按交易日横截面聚合：
//     score = 0 if |pct|<0.1 else min(floor(|pct|)+1, 10)   （涨跌对称幅度分）
//     U = 上涨票 score 和；D = 下跌票 score 和（均非负）
//     up_count = pct>0 家数；down_count = pct<0 家数
//     n_valid  = 当日有前收（非停牌）票数，含 |pct|<0.1 的平盘票
//     score_ratio = U/(U+D)         幅度加权多空比，普涨→1 普跌→0 均衡→0.5
//     count_ratio = up_count/n_valid 上涨家数占比（用户所说的「情绪指数」）
//
// 数据由本模块从 vipdoc 日线自行算好后落盘，运行时只读；
// 不读取、不依赖 Python 的 return_cache 或 upscore.bin。
// 缓存文件 database/market_cache/upscore.bin（KLINE_MARKET_CACHE 可覆盖）：
//   头 12B : magic "MSC1" + version(=3) + rows
//   其后 8 列，每列 rows 个、顺序与 dates 一致：
//     dates int32；up_sum/down_sum float32；up_count/down_count/n_valid int32；
//     score_ratio/count_ratio float32
// ============================================================
#include <string>
#include <vector>

namespace market_up_score {

struct Series {
    std::vector<int>   dates;        // YYYYMMDD 升序
    std::vector<float> up_sum;       // 上涨票幅度得分和
    std::vector<float> down_sum;     // 下跌票幅度得分和
    std::vector<int>   up_count;     // 上涨家数
    std::vector<int>   down_count;   // 下跌家数
    std::vector<int>   n_valid;      // 当日有效票数
    std::vector<float> score_ratio;  // U/(U+D)
    std::vector<float> count_ratio;  // up_count/n_valid
    bool ok = false;
};

// 缓存目录 / 文件（默认 database/market_cache，可用 KLINE_MARKET_CACHE 覆盖）。
std::string CacheDir();
std::string CacheFile();

// 从 vipdoc 全市场离线重算并落盘（含复权因子初始化）。返回是否成功。
bool Build(const std::string& vipdoc_root, const std::string& adjust_json_path);

// 读缓存。失败返回 false 并清空输出。
bool Load(Series& out);

// 缓存末日是否覆盖到 vipdoc_end（<=0 表示不检查）。
bool CacheCovers(int vipdoc_end);

// 诊断：打印末几日各口径数值。
void Probe();

}  // namespace market_up_score
