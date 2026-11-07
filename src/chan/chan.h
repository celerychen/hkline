#pragma once
// ============================================================
// chan.h：缠论对外接口（为策略 / 选股 / 回测等模块服务）
// 命名空间：chan
// 输入使用工程数据结构 KLineSeries（src/KLineData.h 的 Bar）
// ============================================================
#include <cstdint>
#include <string>
#include <vector>

#include "KLineData.h"        // 工程：Bar / KLineSeries
#include "chan_common.h"
#include "chan_config.h"

namespace chan {

// 缠论计算结果（对外契约，可序列化）
struct ChanResult {
    struct BiInfo {
        int idx = -1;
        int dir = 0;                 // 0=Up 1=Down
        int begin_klc = -1, end_klc = -1;
        int begin_klu = -1, end_klu = -1;   // 原始K线索引（主图 x 轴用）
        bool is_sure = false;
        float begin_val = 0, end_val = 0;
    };
    struct SegInfo {
        int idx = -1;
        int dir = 0;
        int start_bi = -1, end_bi = -1;
        int begin_klu = -1, end_klu = -1;   // 原始K线索引
        bool is_sure = false;
        float begin_val = 0, end_val = 0;
    };
    struct ZSInfo {
        struct SubZS {          // 子中枢（中枢合并/扩张/嵌套后保留的原始中枢区域）
            int begin_klu = -1, end_klu = -1;
            float low = 0, high = 0;
            bool is_sure = false;
        };
        int idx = -1;
        int begin_bi = -1, end_bi = -1;
        int begin_klu = -1, end_klu = -1;   // 原始K线索引（中枢矩形 x 范围）
        float low = 0, high = 0, peak_low = 0, peak_high = 0;
        bool is_sure = false;
        bool is_one_bi = false;             // 单笔中枢（默认不画）
        std::vector<SubZS> sub_zs;          // 子中枢（扩张/嵌套）
    };
    struct BspInfo {
        int bi_idx = -1;
        bool is_buy = false;
        std::string type;            // "1"/"1p"/"2"/"2s"/"3a"/"3b"（可逗号拼接）
        int klu_idx = -1;
        float price = 0;             // 买卖点价格（= 对应笔的端点值）
    };

    std::vector<BiInfo> bi_list;
    std::vector<SegInfo> seg_list;         // 笔的线段
    std::vector<SegInfo> segseg_list;      // 线段的线段
    std::vector<ZSInfo> zs_list;           // 笔中枢
    std::vector<ZSInfo> segzs_list;        // 线段中枢
    std::vector<BspInfo> bsp_list;         // 笔买卖点
    std::vector<BspInfo> segbsp_list;      // 线段买卖点
};

// 主类：输入 K 线，输出缠论结果
class Chan {
public:
    explicit Chan(const ChanConfig& cfg = ChanConfig());

    // 计算缠论（内部按 chan.py 口径计算 MACD 用于背驰判断）
    ChanResult compute(const KLineSeries& bars);

    // 外部提供 MACD 柱值（长度需与 bars 一致），避免重复计算
    ChanResult compute(const KLineSeries& bars, const std::vector<float>& macd);

private:
    ChanConfig config;
};

}  // namespace chan
