#pragma once
// ============================================================
// chan_bsplist：买卖点列表（对应 CBSPointList<LINE_TYPE>）
// ============================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <utility>
#include <vector>

#include "chan_bsp.h"
#include "chan_common.h"
#include "chan_config.h"
#include "chan_seg.h"
#include "chan_seglist.h"
#include "chan_zs.h"

namespace chan {

template<typename LineT>
class CBSPointList {
public:
    std::map<BspType, std::pair<std::vector<CBS_Point<LineT>*>, std::vector<CBS_Point<LineT>*>>> bsp_store_dict;
    std::map<int, CBS_Point<LineT>*> bsp_store_flat_dict;
    std::vector<CBS_Point<LineT>*> bsp1_list;
    std::map<int, CBS_Point<LineT>*> bsp1_dict;
    BSPointConfig config;
    int last_sure_pos = -1;
    int last_sure_seg_idx = 0;

    explicit CBSPointList(const BSPointConfig& c) : config(c) {}

    void store_add_bsp(BspType bsp_type, CBS_Point<LineT>* bsp) {
        auto& pr = bsp_store_dict[bsp_type];
        (bsp->is_buy ? pr.first : pr.second).push_back(bsp);
        bsp_store_flat_dict[bsp->bi->idx] = bsp;
    }

    void add_bsp1(CBS_Point<LineT>* bsp) {
        bsp1_list.push_back(bsp);
        bsp1_dict[bsp->bi->idx] = bsp;
    }

    void clear_store_end() {
        for (auto& kv : bsp_store_dict) {
            for (int is_buy = 0; is_buy < 2; ++is_buy) {
                auto& vec = is_buy == 0 ? kv.second.first : kv.second.second;
                while (!vec.empty() && vec.back()->bi->get_end_klu()->idx > last_sure_pos) {
                    bsp_store_flat_dict.erase(vec.back()->bi->idx);
                    vec.back()->bi->bsp = nullptr;
                    vec.pop_back();
                }
            }
        }
    }

    void clear_bsp1_end() {
        while (!bsp1_list.empty() && bsp1_list.back()->bi->get_end_klu()->idx > last_sure_pos) {
            bsp1_dict.erase(bsp1_list.back()->bi->idx);
            bsp1_list.pop_back();
        }
    }

    size_t size() const { return bsp_store_flat_dict.size(); }

    void update_last_pos(CSegListComm<LineT>* seg_list) {
        last_sure_pos = -1;
        last_sure_seg_idx = 0;
        for (int i = (int)seg_list->size() - 1; i >= 0; --i) {
            CSeg<LineT>* seg = (*seg_list)[i];
            if (seg->is_sure) {
                last_sure_pos = seg->end_bi->get_begin_klu()->idx;
                last_sure_seg_idx = seg->idx;
                return;
            }
        }
    }

    bool seg_need_cal(CSeg<LineT>* seg) { return seg->end_bi->get_end_klu()->idx > last_sure_pos; }

    void add_bs(BspType bs_type, LineT* bi, CBS_Point<LineT>* relate_bsp1, bool is_target_bsp = true,
                const std::map<std::string, float>* feature_dict = nullptr) {
        bool is_buy = bi->is_down();
        auto it = bsp_store_flat_dict.find(bi->idx);
        if (it != bsp_store_flat_dict.end()) {
            CBS_Point<LineT>* exist = it->second;
            exist->add_another_bsp_prop(bs_type, relate_bsp1);
            if (feature_dict) for (auto& kv : *feature_dict) exist->features[kv.first] = kv.second;
            return;
        }
        const PointConfig& cfg = config.get(is_buy);
        if (std::find(cfg.target_types.begin(), cfg.target_types.end(), bs_type) == cfg.target_types.end())
            is_target_bsp = false;
        if (is_target_bsp || bs_type == BspType::T1 || bs_type == BspType::T1P) {
            CBS_Point<LineT>* bsp = new CBS_Point<LineT>(bi, is_buy, bs_type, relate_bsp1, feature_dict);
            if (is_target_bsp) store_add_bsp(bs_type, bsp);
            else bsp->bi->bsp = nullptr;
            if (bs_type == BspType::T1 || bs_type == BspType::T1P) add_bsp1(bsp);
        }
    }

    void cal(std::vector<LineT*>& bi_list, CSegListComm<LineT>* seg_list) {
        clear_store_end();
        clear_bsp1_end();
        cal_seg_bs1point(seg_list, bi_list);
        cal_seg_bs2point(seg_list, bi_list);
        cal_seg_bs3point(seg_list, bi_list);
        update_last_pos(seg_list);
    }

    // ---- 1 类买卖点 ----
    void cal_seg_bs1point(CSegListComm<LineT>* seg_list, std::vector<LineT*>& bi_list) {
        for (size_t i = (size_t)last_sure_seg_idx; i < seg_list->size(); ++i) {
            CSeg<LineT>* seg = (*seg_list)[i];
            if (!seg_need_cal(seg)) continue;
            cal_single_bs1point(seg, bi_list);
        }
    }

    void cal_single_bs1point(CSeg<LineT>* seg, std::vector<LineT*>& bi_list) {
        const PointConfig& conf = config.get(seg->is_down());
        int zs_cnt = conf.bsp1_only_multibi_zs ? seg->get_multi_bi_zs_cnt() : (int)seg->zs_lst.size();
        bool is_target_bsp = (conf.min_zs_cnt <= 0 || zs_cnt >= conf.min_zs_cnt);
        bool cond = !seg->zs_lst.empty() && !seg->zs_lst.back()->is_one_bi_zs() &&
                    ((seg->zs_lst.back()->bi_out && seg->zs_lst.back()->bi_out->idx >= seg->end_bi->idx) ||
                     seg->zs_lst.back()->bi_lst.back()->idx >= seg->end_bi->idx) &&
                    seg->end_bi->idx - seg->zs_lst.back()->get_bi_in()->idx > 2;
        if (cond) treat_bsp1(seg, conf, is_target_bsp);
        else treat_pz_bsp1(seg, conf, bi_list, is_target_bsp);
    }

    void treat_bsp1(CSeg<LineT>* seg, const PointConfig& conf, bool is_target_bsp) {
        CZS<LineT>* last_zs = seg->zs_lst.back();
        std::pair<bool, float> peak = last_zs->out_bi_is_peak(seg->end_bi->idx);
        if (conf.bs1_peak && !peak.first) is_target_bsp = false;
        std::pair<bool, float> diver = last_zs->is_divergence(conf, seg->end_bi);
        if (!diver.first) is_target_bsp = false;
        std::map<std::string, float> feat = {
            {"divergence_rate", diver.second},
            {"zs_cnt", (float)seg->zs_lst.size()},
        };
        add_bs(BspType::T1, seg->end_bi, nullptr, is_target_bsp, &feat);
    }

    void treat_pz_bsp1(CSeg<LineT>* seg, const PointConfig& conf, std::vector<LineT*>& bi_list, bool is_target_bsp) {
        LineT* last_bi = seg->end_bi;
        int pre_idx = last_bi->idx - 2;
        if (pre_idx < 0) pre_idx += (int)bi_list.size();
        if (pre_idx < 0 || pre_idx >= (int)bi_list.size()) return;
        LineT* pre_bi = bi_list[pre_idx];
        if (last_bi->seg_idx != pre_bi->seg_idx) return;
        if (last_bi->dir != seg->dir) return;
        if (last_bi->is_down() && last_bi->_low() > pre_bi->_low()) return;
        if (last_bi->is_up() && last_bi->_high() < pre_bi->_high()) return;
        float in_metric = pre_bi->cal_macd_metric(conf.macd_algo, false);
        float out_metric = last_bi->cal_macd_metric(conf.macd_algo, true);
        bool is_diver = out_metric <= conf.divergence_rate * in_metric;
        float divergence_rate = out_metric / (in_metric + 1e-7f);
        if (!is_diver) is_target_bsp = false;
        std::map<std::string, float> feat = {
            {"divergence_rate", divergence_rate},
            {"bsp1_bi_amp", last_bi->amp()},
        };
        add_bs(BspType::T1P, last_bi, nullptr, is_target_bsp, &feat);
    }

    // ---- 2 类买卖点 ----
    void cal_seg_bs2point(CSegListComm<LineT>* seg_list, std::vector<LineT*>& bi_list) {
        for (size_t i = (size_t)last_sure_seg_idx; i < seg_list->size(); ++i) {
            CSeg<LineT>* seg = (*seg_list)[i];
            const PointConfig& conf = config.get(seg->is_down());
            if (std::find(conf.target_types.begin(), conf.target_types.end(), BspType::T2) == conf.target_types.end() &&
                std::find(conf.target_types.begin(), conf.target_types.end(), BspType::T2S) == conf.target_types.end())
                continue;
            if (!seg_need_cal(seg)) continue;
            treat_bsp2(seg, seg_list, bi_list);
        }
    }

    void treat_bsp2(CSeg<LineT>* seg, CSegListComm<LineT>* seg_list, std::vector<LineT*>& bi_list) {
        PointConfig BSP_CONF;
        LineT* bsp1_bi = nullptr;
        CBS_Point<LineT>* real_bsp1 = nullptr;
        LineT* bsp2_bi = nullptr;
        LineT* break_bi = nullptr;
        if (seg_list->size() > 1) {
            BSP_CONF = config.get(seg->is_down());
            bsp1_bi = seg->end_bi;
            auto it = bsp1_dict.find(bsp1_bi->idx);
            real_bsp1 = (it != bsp1_dict.end()) ? it->second : nullptr;
            if (bsp1_bi->idx + 2 >= (int)bi_list.size()) return;
            break_bi = bi_list[bsp1_bi->idx + 1];
            bsp2_bi = bi_list[bsp1_bi->idx + 2];
        } else {
            BSP_CONF = config.get(seg->is_up());
            if (bi_list.size() == 1) return;
            bsp2_bi = bi_list[1];
            break_bi = bi_list[0];
        }
        if (BSP_CONF.bsp2_follow_1 &&
            (bsp1_bi == nullptr || bsp_store_flat_dict.find(bsp1_bi->idx) == bsp_store_flat_dict.end()))
            return;
        float retrace_rate = bsp2_bi->amp() / break_bi->amp();
        bool bsp2_flag = retrace_rate <= BSP_CONF.max_bs2_rate;
        if (bsp2_flag) {
            std::map<std::string, float> feat = {
                {"bsp2_retrace_rate", retrace_rate},
                {"bsp2_break_bi_amp", break_bi->amp()},
                {"bsp2_bi_amp", bsp2_bi->amp()},
            };
            add_bs(BspType::T2, bsp2_bi, real_bsp1, true, &feat);
        } else if (BSP_CONF.bsp2s_follow_2) {
            return;
        }
        if (std::find(config.get(seg->is_down()).target_types.begin(),
                      config.get(seg->is_down()).target_types.end(), BspType::T2S) ==
            config.get(seg->is_down()).target_types.end())
            return;
        treat_bsp2s(seg_list, bi_list, bsp2_bi, break_bi, real_bsp1, BSP_CONF);
    }

    void treat_bsp2s(CSegListComm<LineT>* seg_list, std::vector<LineT*>& bi_list, LineT* bsp2_bi,
                     LineT* break_bi, CBS_Point<LineT>* real_bsp1, const PointConfig& BSP_CONF) {
        int bias = 2;
        float _low = 0, _high = 0;
        while (bsp2_bi->idx + bias < (int)bi_list.size()) {
            LineT* bsp2s_bi = bi_list[bsp2_bi->idx + bias];
            if (BSP_CONF.has_max_bsp2s_lv && (float)bias / 2 > BSP_CONF.max_bsp2s_lv) break;
            if (bsp2s_bi->seg_idx != bsp2_bi->seg_idx &&
                (bsp2s_bi->seg_idx < (int)seg_list->size() - 1 || bsp2s_bi->seg_idx - bsp2_bi->seg_idx >= 2 ||
                 (*seg_list)[bsp2_bi->seg_idx]->is_sure))
                break;
            if (bias == 2) {
                if (!has_overlap(bsp2_bi->_low(), bsp2_bi->_high(), bsp2s_bi->_low(), bsp2s_bi->_high())) break;
                _low = std::max(bsp2_bi->_low(), bsp2s_bi->_low());
                _high = std::min(bsp2_bi->_high(), bsp2s_bi->_high());
            } else if (!has_overlap(_low, _high, bsp2s_bi->_low(), bsp2s_bi->_high())) {
                break;
            }
            if (bsp2s_break_bsp1(bsp2s_bi, break_bi)) break;
            float retrace_rate = std::fabs(bsp2s_bi->get_end_val() - break_bi->get_end_val()) / break_bi->amp();
            if (retrace_rate > BSP_CONF.max_bs2_rate) break;
            std::map<std::string, float> feat = {
                {"bsp2s_retrace_rate", retrace_rate},
                {"bsp2s_break_bi_amp", break_bi->amp()},
                {"bsp2s_bi_amp", bsp2s_bi->amp()},
                {"bsp2s_lv", (float)bias / 2},
            };
            add_bs(BspType::T2S, bsp2s_bi, real_bsp1, true, &feat);
            bias += 2;
        }
    }

    // ---- 3 类买卖点 ----
    void cal_seg_bs3point(CSegListComm<LineT>* seg_list, std::vector<LineT*>& bi_list) {
        for (size_t i = (size_t)last_sure_seg_idx; i < seg_list->size(); ++i) {
            CSeg<LineT>* seg = (*seg_list)[i];
            if (!seg_need_cal(seg)) continue;
            const PointConfig& conf = config.get(seg->is_down());
            if (std::find(conf.target_types.begin(), conf.target_types.end(), BspType::T3A) == conf.target_types.end() &&
                std::find(conf.target_types.begin(), conf.target_types.end(), BspType::T3B) == conf.target_types.end())
                continue;
            LineT* bsp1_bi = nullptr;
            CBS_Point<LineT>* real_bsp1 = nullptr;
            int bsp1_bi_idx = -1;
            CSeg<LineT>* next_seg = nullptr;
            int next_seg_idx = seg->idx;
            PointConfig BSP_CONF;
            if (seg_list->size() > 1) {
                bsp1_bi = seg->end_bi;
                bsp1_bi_idx = bsp1_bi->idx;
                BSP_CONF = config.get(seg->is_down());
                auto it = bsp1_dict.find(bsp1_bi->idx);
                real_bsp1 = (it != bsp1_dict.end()) ? it->second : nullptr;
                next_seg = seg->next;
                next_seg_idx = seg->idx + 1;
            } else {
                next_seg = seg;
                next_seg_idx = seg->idx;
                BSP_CONF = config.get(seg->is_up());
            }
            if (BSP_CONF.bsp3_follow_1 &&
                (bsp1_bi == nullptr || bsp_store_flat_dict.find(bsp1_bi->idx) == bsp_store_flat_dict.end()))
                continue;
            if (next_seg) treat_bsp3_after(seg_list, next_seg, BSP_CONF, bi_list, real_bsp1, bsp1_bi_idx, next_seg_idx);
            treat_bsp3_before(seg_list, seg, next_seg, bsp1_bi, BSP_CONF, bi_list, real_bsp1, next_seg_idx);
        }
    }

    void treat_bsp3_after(CSegListComm<LineT>* seg_list, CSeg<LineT>* next_seg, const PointConfig& BSP_CONF,
                          std::vector<LineT*>& bi_list, CBS_Point<LineT>* real_bsp1, int bsp1_bi_idx, int next_seg_idx) {
        CZS<LineT>* first_zs = next_seg->get_first_multi_bi_zs();
        if (first_zs == nullptr) return;
        if (BSP_CONF.strict_bsp3 && first_zs->get_bi_in()->idx != bsp1_bi_idx + 1) return;
        const PointConfig& cfg = config.get(next_seg->is_down());
        int bsp3a_max_zs_cnt = cfg.bsp3a_max_zs_cnt;
        std::vector<CZS<LineT>*> multi = next_seg->get_multi_bi_zs_lst();
        for (int zs_idx = 0; zs_idx < (int)multi.size(); ++zs_idx) {
            CZS<LineT>* zs = multi[zs_idx];
            if (zs_idx >= bsp3a_max_zs_cnt) break;
            if (zs->bi_out == nullptr || zs->bi_out->idx + 1 >= (int)bi_list.size()) break;
            LineT* bsp3_bi = bi_list[zs->bi_out->idx + 1];
            int ps_idx = bsp3_bi->parent_seg_idx();
            if (ps_idx == -1) {
                if (next_seg->idx != (int)seg_list->size() - 1) break;
            } else if (ps_idx != next_seg->idx) {
                if (bsp3_bi->parent_seg_bi_cnt_ge3()) break;
            }
            if (bsp3_bi->dir == next_seg->dir) break;
            if (bsp3_bi->seg_idx != next_seg_idx && next_seg_idx < (int)seg_list->size() - 2) break;
            if (bsp3_back2zs(bsp3_bi, zs)) continue;
            bool bsp3_peak_zs = bsp3_break_zspeak(bsp3_bi, zs);
            if (BSP_CONF.bsp3_peak && !bsp3_peak_zs) continue;
            std::map<std::string, float> feat = {
                {"bsp3_zs_height", (zs->high - zs->low) / zs->low},
                {"bsp3_bi_amp", bsp3_bi->amp()},
            };
            add_bs(BspType::T3A, bsp3_bi, real_bsp1, true, &feat);
        }
    }

    void treat_bsp3_before(CSegListComm<LineT>* seg_list, CSeg<LineT>* seg, CSeg<LineT>* next_seg, LineT* bsp1_bi,
                           const PointConfig& BSP_CONF, std::vector<LineT*>& bi_list, CBS_Point<LineT>* real_bsp1,
                           int next_seg_idx) {
        CZS<LineT>* cmp_zs = seg->get_final_multi_bi_zs();
        if (cmp_zs == nullptr) return;
        if (bsp1_bi == nullptr) return;
        if (BSP_CONF.strict_bsp3 && (cmp_zs->bi_out == nullptr || cmp_zs->bi_out->idx != bsp1_bi->idx)) return;
        int end_bi_idx = cal_bsp3_bi_end_idx(next_seg);
        for (int k = bsp1_bi->idx + 2; k < (int)bi_list.size(); k += 2) {
            LineT* bsp3_bi = bi_list[k];
            if (bsp3_bi->idx > end_bi_idx) break;
            if (bsp3_bi->seg_idx != next_seg_idx && bsp3_bi->seg_idx < (int)seg_list->size() - 1) break;
            if (bsp3_back2zs(bsp3_bi, cmp_zs)) continue;
            std::map<std::string, float> feat = {
                {"bsp3_zs_height", (cmp_zs->high - cmp_zs->low) / cmp_zs->low},
                {"bsp3_bi_amp", bsp3_bi->amp()},
            };
            add_bs(BspType::T3B, bsp3_bi, real_bsp1, true, &feat);
            break;
        }
    }

    std::vector<CBS_Point<LineT>*> get_sorted_bsp_list() {
        std::vector<CBS_Point<LineT>*> res;
        for (auto& kv : bsp_store_dict) {
            for (auto* p : kv.second.first) res.push_back(p);
            for (auto* p : kv.second.second) res.push_back(p);
        }
        std::sort(res.begin(), res.end(),
                  [](CBS_Point<LineT>* a, CBS_Point<LineT>* b) { return a->bi->idx < b->bi->idx; });
        return res;
    }
};

// 辅助函数
template<typename LineT>
bool bsp2s_break_bsp1(LineT* bsp2s_bi, LineT* bsp2_break_bi) {
    return (bsp2s_bi->is_down() && bsp2s_bi->_low() < bsp2_break_bi->_low()) ||
           (bsp2s_bi->is_up() && bsp2s_bi->_high() > bsp2_break_bi->_high());
}

template<typename LineT, typename ZsT>
bool bsp3_back2zs(LineT* bsp3_bi, ZsT* zs) {
    return (bsp3_bi->is_down() && bsp3_bi->_low() < zs->high) ||
           (bsp3_bi->is_up() && bsp3_bi->_high() > zs->low);
}

template<typename LineT, typename ZsT>
bool bsp3_break_zspeak(LineT* bsp3_bi, ZsT* zs) {
    return (bsp3_bi->is_down() && bsp3_bi->_high() >= zs->peak_high) ||
           (bsp3_bi->is_up() && bsp3_bi->_low() <= zs->peak_low);
}

template<typename LineT>
int cal_bsp3_bi_end_idx(CSeg<LineT>* seg) {
    if (seg == nullptr) return 1 << 30;
    if (seg->get_multi_bi_zs_cnt() == 0 && seg->next == nullptr) return 1 << 30;
    int end_bi_idx = seg->end_bi->idx - 1;
    for (CZS<LineT>* zs : seg->zs_lst) {
        if (zs->is_one_bi_zs()) continue;
        if (zs->bi_out != nullptr) { end_bi_idx = zs->bi_out->idx; break; }
    }
    return end_bi_idx;
}

}  // namespace chan
