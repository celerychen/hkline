#pragma once
// ============================================================
// chan_config：缠论配置（对应 BiConfig / SegConfig / ZSConfig / BSPointConfig / ChanConfig）
// ============================================================
#include <string>
#include <vector>
#include <limits>

#include "chan_common.h"

namespace chan {

struct BiConfig {
    std::string bi_algo = "normal";                 // normal | fx
    bool is_strict = true;                          // 严格笔
    FxCheckMethod bi_fx_check = FxCheckMethod::Strict;  // 分形校验方法
    bool gap_as_kl = false;                         // 缺口算一根K线（ChanConfig 默认 False）
    bool bi_end_is_peak = true;                     // 笔尾是极值
    bool bi_allow_sub_peak = true;                  // 允许次高低点成笔
};

struct SegConfig {
    std::string seg_algo = "chan";                  // chan | break | 1+1
    LeftSegMethod left_method = LeftSegMethod::Peak;
};

struct ZSConfig {
    bool need_combine = true;
    std::string zs_combine_mode = "zs";             // zs | peak
    bool one_bi_zs = false;
    std::string zs_algo = "normal";                 // normal | over_seg | auto
};

struct PointConfig {
    float divergence_rate = std::numeric_limits<float>::infinity();
    int min_zs_cnt = 1;
    bool bsp1_only_multibi_zs = true;
    float max_bs2_rate = 0.9999f;
    MacdAlgo macd_algo = MacdAlgo::Peak;
    bool bs1_peak = true;
    std::vector<BspType> target_types;
    bool bsp2_follow_1 = true;
    bool bsp3_follow_1 = true;
    bool bsp3_peak = false;
    bool bsp2s_follow_2 = false;
    float max_bsp2s_lv = 0.0f;      // 需配合 has_max_bsp2s_lv
    bool has_max_bsp2s_lv = false;
    bool strict_bsp3 = false;
    int bsp3a_max_zs_cnt = 1;

    PointConfig();
};

struct BSPointConfig {
    PointConfig b_conf;
    PointConfig s_conf;
    const PointConfig& get(bool is_buy) const { return is_buy ? b_conf : s_conf; }
    PointConfig& get(bool is_buy) { return is_buy ? b_conf : s_conf; }
};

struct ChanConfig {
    BiConfig bi;
    SegConfig seg;
    ZSConfig zs;
    BSPointConfig bs_point;        // 笔买卖点
    BSPointConfig seg_bs_point;    // 线段买卖点
    bool kl_data_check = true;
    int max_kl_misalign_cnt = 2;
    int max_kl_inconsistent_cnt = 5;
    MacdAlgo macd_algo = MacdAlgo::Peak;
    bool trigger_step = false;

    ChanConfig();
};

}  // namespace chan
