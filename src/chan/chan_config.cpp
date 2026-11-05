#include "chan_config.h"

namespace chan {

PointConfig::PointConfig() {
    target_types = {BspType::T1, BspType::T1P, BspType::T2,
                    BspType::T2S, BspType::T3A, BspType::T3B};
}

ChanConfig::ChanConfig() {
    // 线段买卖点：默认 macd_algo=slope，且 bsp1_only_multibi_zs=false（对应 ChanConfig.py）
    seg_bs_point.b_conf.macd_algo = MacdAlgo::Slope;
    seg_bs_point.s_conf.macd_algo = MacdAlgo::Slope;
    seg_bs_point.b_conf.bsp1_only_multibi_zs = false;
    seg_bs_point.s_conf.bsp1_only_multibi_zs = false;
}

}  // namespace chan
