#pragma once
// ============================================================
// chan_zslist：中枢列表（对应 CZSList），模板参数为 笔 或 线段
// ============================================================
#include <algorithm>
#include <string>
#include <vector>

#include "chan_config.h"
#include "chan_seglist.h"
#include "chan_zs.h"

namespace chan {

template<typename LineT>
class CZSList {
public:
    std::vector<CZS<LineT>*> zs_lst;
    ZSConfig config;
    std::vector<LineT*> free_item_lst;
    int last_sure_pos = -1;
    int last_seg_idx = 0;

    explicit CZSList(const ZSConfig& c) : config(c) {}

    size_t size() const { return zs_lst.size(); }
    bool empty() const { return zs_lst.empty(); }
    CZS<LineT>* operator[](size_t i) const { return zs_lst[i]; }
    CZS<LineT>* back() const { return zs_lst.back(); }

    void update_last_pos(CSegListComm<LineT>* seg_list) {
        last_sure_pos = -1;
        last_seg_idx = 0;
        for (int i = (int)seg_list->size() - 1; i >= 0; --i) {
            CSeg<LineT>* seg = (*seg_list)[i];
            if (seg->is_sure) {
                last_sure_pos = seg->start_bi->idx;
                last_seg_idx = seg->idx;
                return;
            }
        }
    }

    bool seg_need_cal(CSeg<LineT>* seg) { return seg->start_bi->idx >= last_sure_pos; }

    void add_to_free_lst(LineT* item, bool is_sure, const std::string& zs_algo) {
        if (!free_item_lst.empty() && item->idx == free_item_lst.back()->idx) free_item_lst.pop_back();
        free_item_lst.push_back(item);
        CZS<LineT>* res = try_construct_zs(free_item_lst, is_sure, zs_algo);
        if (res != nullptr && res->begin_bi->idx > 0) {
            zs_lst.push_back(res);
            clear_free_lst();
            try_combine();
        }
    }

    void clear_free_lst() { free_item_lst.clear(); }

    void update(LineT* bi, bool is_sure = true) {
        if (free_item_lst.empty() && try_add_to_end(bi)) {
            try_combine();
            return;
        }
        add_to_free_lst(bi, is_sure, "normal");
    }

    bool try_add_to_end(LineT* bi) { return zs_lst.empty() ? false : zs_lst.back()->try_add_to_end(bi); }

    void add_zs_from_bi_range(std::vector<LineT*>& seg_bi_lst, BiDir seg_dir, bool seg_is_sure) {
        int deal_bi_cnt = 0;
        for (LineT* bi : seg_bi_lst) {
            if (bi->dir == seg_dir) continue;
            if (deal_bi_cnt < 1) {
                add_to_free_lst(bi, seg_is_sure, "normal");
                deal_bi_cnt += 1;
            } else {
                update(bi, seg_is_sure);
            }
        }
    }

    CZS<LineT>* try_construct_zs(std::vector<LineT*> lst, bool is_sure, const std::string& zs_algo) {
        if (zs_algo == "normal") {
            if (!config.one_bi_zs) {
                if (lst.size() == 1) return nullptr;
                if (lst.size() > 2) lst = std::vector<LineT*>(lst.end() - 2, lst.end());
            }
        } else if (zs_algo == "over_seg") {
            if (lst.size() < 3) return nullptr;
            lst = std::vector<LineT*>(lst.end() - 3, lst.end());
            if (lst[0]->dir == lst[0]->parent_seg_dir()) return nullptr;
        }
        float min_high = lst[0]->_high(), max_low = lst[0]->_low();
        for (LineT* item : lst) {
            min_high = std::min(min_high, item->_high());
            max_low = std::max(max_low, item->_low());
        }
        if (min_high > max_low) return new CZS<LineT>(lst, is_sure);
        return nullptr;
    }

    void update_overseg_zs(LineT* bi) {
        if (!zs_lst.empty() && free_item_lst.empty()) {
            if (bi->next == nullptr) return;
            if (bi->idx - zs_lst.back()->end_bi->idx <= 1 && zs_lst.back()->in_range(bi->next) &&
                zs_lst.back()->try_add_to_end(bi))
                return;
        }
        if (!zs_lst.empty() && free_item_lst.empty() && zs_lst.back()->in_range(bi) &&
            bi->idx - zs_lst.back()->end_bi->idx <= 1)
            return;
        add_to_free_lst(bi, bi->is_sure, "over_seg");
    }

    void try_combine() {
        if (!config.need_combine) return;
        while (zs_lst.size() >= 2 &&
               zs_lst[zs_lst.size() - 2]->combine(zs_lst.back(), config.zs_combine_mode))
            zs_lst.pop_back();
    }

    void cal_bi_zs(std::vector<LineT*>& bi_lst, CSegListComm<LineT>* seg_lst) {
        while (!zs_lst.empty() && zs_lst.back()->begin_bi->idx >= last_sure_pos) zs_lst.pop_back();
        if (config.zs_algo == "normal") {
            for (size_t i = (size_t)last_seg_idx; i < seg_lst->size(); ++i) {
                CSeg<LineT>* seg = (*seg_lst)[i];
                if (!seg_need_cal(seg)) continue;
                clear_free_lst();
                std::vector<LineT*> seg_bi_lst(bi_lst.begin() + seg->start_bi->idx,
                                               bi_lst.begin() + seg->end_bi->idx + 1);
                add_zs_from_bi_range(seg_bi_lst, seg->dir, seg->is_sure);
            }
            if (seg_lst->size()) {
                clear_free_lst();
                CSeg<LineT>* last_seg = (*seg_lst)[seg_lst->size() - 1];
                std::vector<LineT*> tail(bi_lst.begin() + last_seg->end_bi->idx + 1, bi_lst.end());
                add_zs_from_bi_range(tail, revert_bi_dir(last_seg->dir), false);
            }
        } else if (config.zs_algo == "over_seg") {
            clear_free_lst();
            int begin_bi_idx = zs_lst.empty() ? 0 : zs_lst.back()->end_bi->idx + 1;
            for (size_t i = (size_t)begin_bi_idx; i < bi_lst.size(); ++i) update_overseg_zs(bi_lst[i]);
        } else if (config.zs_algo == "auto") {
            bool sure_seg_appear = false;
            bool exist_sure_seg = seg_lst->exist_sure_seg();
            for (size_t i = (size_t)last_seg_idx; i < seg_lst->size(); ++i) {
                CSeg<LineT>* seg = (*seg_lst)[i];
                if (seg->is_sure) sure_seg_appear = true;
                if (!seg_need_cal(seg)) continue;
                if (seg->is_sure || (!sure_seg_appear && exist_sure_seg)) {
                    clear_free_lst();
                    std::vector<LineT*> seg_bi_lst(bi_lst.begin() + seg->start_bi->idx,
                                                   bi_lst.begin() + seg->end_bi->idx + 1);
                    add_zs_from_bi_range(seg_bi_lst, seg->dir, seg->is_sure);
                } else {
                    clear_free_lst();
                    for (size_t k = (size_t)seg->start_bi->idx; k < bi_lst.size(); ++k) update_overseg_zs(bi_lst[k]);
                    break;
                }
            }
        } else {
            throw CChanException("unknown zs_algo", ErrCode::ParaError);
        }
        update_last_pos(seg_lst);
    }
};

// 计算线段内的中枢（对应 update_zs_in_seg）：回填 seg.zs_lst 与 zs.bi_in/bi_out/bi_lst
template<typename LineT>
void update_zs_in_seg(std::vector<LineT*>& bi_list, CSegListComm<LineT>* seg_list, CZSList<LineT>* zs_list) {
    int sure_seg_cnt = 0;
    for (int seg_idx = (int)seg_list->size() - 1; seg_idx >= 0; --seg_idx) {
        CSeg<LineT>* seg = (*seg_list)[seg_idx];
        if (seg->ele_inside_is_sure) break;
        if (seg->is_sure) sure_seg_cnt += 1;
        seg->clear_zs_lst();
        for (int _zs_idx = (int)zs_list->size() - 1; _zs_idx >= 0; --_zs_idx) {
            CZS<LineT>* zs = (*zs_list)[_zs_idx];
            if (zs->end->idx < seg->start_bi->get_begin_klu()->idx) break;
            if (zs->is_inside(seg)) seg->add_zs(zs);
            zs->set_bi_in(bi_list[zs->begin_bi->idx - 1]);
            if (zs->end_bi->idx + 1 < (int)bi_list.size())
                zs->set_bi_out(bi_list[zs->end_bi->idx + 1]);
            std::vector<LineT*> zs_bi(bi_list.begin() + zs->begin_bi->idx, bi_list.begin() + zs->end_bi->idx + 1);
            zs->set_bi_lst(zs_bi);
        }
        if (sure_seg_cnt > 2) {
            if (!seg->ele_inside_is_sure) seg->ele_inside_is_sure = true;
        }
    }
}

}  // namespace chan
