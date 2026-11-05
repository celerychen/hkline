#pragma once
// ============================================================
// chan_seglist：线段列表（对应 CSegListComm<T> / CSegListChan）
// seg_dir 参数约定：-1 = None（用 end_bi 的方向）、0 = Up、1 = Down
// ============================================================
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "chan_bilist.h"
#include "chan_common.h"
#include "chan_config.h"
#include "chan_seg.h"

namespace chan {

template<typename SubT>
class CSegListComm {
public:
    std::vector<CSeg<SubT>*> lst;
    SegType lv;
    SegConfig config;

    CSegListComm(const SegConfig& c, SegType l) : lv(l), config(c) {}
    virtual ~CSegListComm() {}

    size_t size() const { return lst.size(); }
    CSeg<SubT>* operator[](size_t i) const { return lst[i]; }
    CSeg<SubT>* back() const { return lst.back(); }
    bool empty() const { return lst.empty(); }

    virtual void update(std::vector<SubT*>& bi_lst) = 0;

    bool left_bi_break(std::vector<SubT*>& bi_lst) {
        if (lst.empty()) return false;
        SubT* last_seg_end_bi = lst.back()->end_bi;
        for (size_t i = (size_t)(last_seg_end_bi->idx + 1); i < bi_lst.size(); ++i) {
            SubT* bi = bi_lst[i];
            if (last_seg_end_bi->is_up() && bi->_high() > last_seg_end_bi->_high()) return true;
            if (last_seg_end_bi->is_down() && bi->_low() < last_seg_end_bi->_low()) return true;
        }
        return false;
    }

    void collect_first_seg(std::vector<SubT*>& bi_lst) {
        if (bi_lst.size() < 3) return;
        if (config.left_method == LeftSegMethod::Peak) {
            float hi = bi_lst[0]->_high(), lo = bi_lst[0]->_low();
            for (auto* bi : bi_lst) { hi = std::max(hi, bi->_high()); lo = std::min(lo, bi->_low()); }
            if (std::fabs(hi - bi_lst[0]->get_begin_val()) >= std::fabs(lo - bi_lst[0]->get_begin_val())) {
                SubT* peak_bi = find_peak_bi(bi_lst, true);
                add_new_seg(bi_lst, peak_bi->idx, false, 0, false, "0seg_find_high");
            } else {
                SubT* peak_bi = find_peak_bi(bi_lst, false);
                add_new_seg(bi_lst, peak_bi->idx, false, 1, false, "0seg_find_low");
            }
            collect_left_as_seg(bi_lst);
        } else if (config.left_method == LeftSegMethod::All) {
            int d = (bi_lst.back()->get_end_val() >= bi_lst[0]->get_begin_val()) ? 0 : 1;
            add_new_seg(bi_lst, bi_lst.back()->idx, false, d, false, "0seg_collect_all");
        } else {
            throw CChanException("unknown seg left_method", ErrCode::ParaError);
        }
    }

    void collect_left_seg_peak_method(SubT* last_seg_end_bi, std::vector<SubT*>& bi_lst) {
        bool find_new_seg = false;
        size_t from = (size_t)(last_seg_end_bi->idx + 3);
        if (from > bi_lst.size()) from = bi_lst.size();
        std::vector<SubT*> sub(bi_lst.begin() + from, bi_lst.end());
        if (last_seg_end_bi->is_down()) {
            SubT* peak_bi = find_peak_bi(sub, true);
            if (peak_bi && peak_bi->idx - last_seg_end_bi->idx >= 3) {
                add_new_seg(bi_lst, peak_bi->idx, false, 0, true, "collectleft_find_high");
                find_new_seg = true;
            }
        } else {
            SubT* peak_bi = find_peak_bi(sub, false);
            if (peak_bi && peak_bi->idx - last_seg_end_bi->idx >= 3) {
                add_new_seg(bi_lst, peak_bi->idx, false, 1, true, "collectleft_find_low");
                find_new_seg = true;
            }
        }
        last_seg_end_bi = lst.back()->end_bi;
        if (!find_new_seg) collect_left_as_seg(bi_lst);
        else collect_left_seg_peak_method(last_seg_end_bi, bi_lst);
    }

    void collect_segs(std::vector<SubT*>& bi_lst) {
        SubT* last_bi = bi_lst.back();
        SubT* last_seg_end_bi = lst.back()->end_bi;
        if (last_bi->idx - last_seg_end_bi->idx < 3) return;
        size_t from = (size_t)(last_seg_end_bi->idx + 3);
        if (from > bi_lst.size()) from = bi_lst.size();
        std::vector<SubT*> sub(bi_lst.begin() + from, bi_lst.end());
        if (last_seg_end_bi->is_down() && last_bi->get_end_val() <= last_seg_end_bi->get_end_val()) {
            SubT* peak_bi = find_peak_bi(sub, true);
            if (peak_bi) {
                add_new_seg(bi_lst, peak_bi->idx, false, 0, true, "collectleft_find_high_force");
                collect_left_seg(bi_lst);
            }
        } else if (last_seg_end_bi->is_up() && last_bi->get_end_val() >= last_seg_end_bi->get_end_val()) {
            SubT* peak_bi = find_peak_bi(sub, false);
            if (peak_bi) {
                add_new_seg(bi_lst, peak_bi->idx, false, 1, true, "collectleft_find_low_force");
                collect_left_seg(bi_lst);
            }
        } else if (config.left_method == LeftSegMethod::All) {
            collect_left_as_seg(bi_lst);
        } else if (config.left_method == LeftSegMethod::Peak) {
            collect_left_seg_peak_method(last_seg_end_bi, bi_lst);
        } else {
            throw CChanException("unknown seg left_method", ErrCode::ParaError);
        }
    }

    void collect_left_seg(std::vector<SubT*>& bi_lst) {
        if (lst.empty()) {
            collect_first_seg(bi_lst);
        } else {
            collect_segs(bi_lst);
            if (!bi_lst.empty() && !lst.empty() &&
                bi_lst.back()->idx - lst.back()->bi_list.back()->idx > 2 && !lst.back()->is_sure) {
                lst.pop_back();
                collect_left_seg(bi_lst);
            }
        }
    }

    void collect_left_as_seg(std::vector<SubT*>& bi_lst) {
        SubT* last_bi = bi_lst.back();
        SubT* last_seg_end_bi = lst.back()->end_bi;
        if (last_seg_end_bi->idx + 1 >= (int)bi_lst.size()) return;
        if (last_seg_end_bi->dir == last_bi->dir) add_new_seg(bi_lst, last_bi->idx - 1, false, -1, true, "collect_left_1");
        else add_new_seg(bi_lst, last_bi->idx, false, -1, true, "collect_left_0");
    }

    bool try_add_new_seg(std::vector<SubT*>& bi_lst, int end_bi_idx, bool is_sure, int seg_dir,
                         bool split_first_seg, const std::string& reason) {
        if (lst.empty() && split_first_seg && end_bi_idx >= 3) {
            std::vector<SubT*> rev;
            for (int k = end_bi_idx - 3; k >= 0; --k) rev.push_back(bi_lst[k]);
            SubT* peak_bi = find_peak_bi(rev, bi_lst[end_bi_idx]->is_down());
            if (peak_bi && (
                (peak_bi->is_down() && (peak_bi->_low() < bi_lst[0]->_low() || peak_bi->idx == 0)) ||
                (peak_bi->is_up() && (peak_bi->_high() > bi_lst[0]->_high() || peak_bi->idx == 0)))) {
                add_new_seg(bi_lst, peak_bi->idx, false, (peak_bi->dir == BiDir::Up ? 0 : 1), true, "split_first_1st");
                add_new_seg(bi_lst, end_bi_idx, false, -1, true, "split_first_2nd");
                return true;
            }
        }
        int bi1_idx = lst.empty() ? 0 : lst.back()->end_bi->idx + 1;
        SubT* bi1 = bi_lst[bi1_idx];
        SubT* bi2 = bi_lst[end_bi_idx];
        CSeg<SubT>* seg = new CSeg<SubT>((int)lst.size(), bi1, bi2, is_sure, seg_dir, reason);
        lst.push_back(seg);
        if (lst.size() >= 2) {
            lst[lst.size() - 2]->next = lst.back();
            lst.back()->pre = lst[lst.size() - 2];
        }
        lst.back()->update_bi_list(bi_lst, bi1_idx, end_bi_idx);
        return true;
    }

    bool add_new_seg(std::vector<SubT*>& bi_lst, int end_bi_idx, bool is_sure, int seg_dir,
                     bool split_first_seg, const std::string& reason) {
        try {
            try_add_new_seg(bi_lst, end_bi_idx, is_sure, seg_dir, split_first_seg, reason);
        } catch (const CChanException& e) {
            if (e.errcode == ErrCode::SegEndValueErr && lst.empty()) return false;
            throw;
        }
        return true;
    }

    bool exist_sure_seg() {
        for (auto* seg : lst) if (seg->is_sure) return true;
        return false;
    }

    // 找极值笔（对应 FindPeakBi）
    SubT* find_peak_bi(std::vector<SubT*>& bi_lst, bool is_high) {
        float peak_val = is_high ? -1e30f : 1e30f;
        SubT* peak_bi = nullptr;
        for (SubT* bi : bi_lst) {
            if ((is_high && bi->get_end_val() >= peak_val && bi->is_up()) ||
                (!is_high && bi->get_end_val() <= peak_val && bi->is_down())) {
                if (bi->pre && bi->pre->pre &&
                    ((is_high && bi->pre->pre->get_end_val() > bi->get_end_val()) ||
                     (!is_high && bi->pre->pre->get_end_val() < bi->get_end_val()))) {
                    continue;
                }
                peak_val = bi->get_end_val();
                peak_bi = bi;
            }
        }
        return peak_bi;
    }
};

// 特征序列法线段列表（对应 CSegListChan），实现见 chan_seglistchan.h
template<typename SubT>
class CSegListChan : public CSegListComm<SubT> {
public:
    CSegListChan(const SegConfig& c, SegType l) : CSegListComm<SubT>(c, l) {}

    void update(std::vector<SubT*>& bi_lst) override;
    void do_init();
    void cal_seg_sure(std::vector<SubT*>& bi_lst, int begin_idx);
    void treat_fx_eigen(CEigenFX<SubT>* fx_eigen, std::vector<SubT*>& bi_lst);
};

// 线段更新并回填每个元素的 seg_idx（对应 cal_seg）
template<typename LineT>
int cal_seg(std::vector<LineT*>& bi_list, CSegListComm<LineT>* seg_list, int last_sure_seg_start_bi_idx) {
    seg_list->update(bi_list);
    if (seg_list->size() == 0) {
        for (LineT* bi : bi_list) bi->set_seg_idx(0);
        return -1;
    }
    CSeg<LineT>* cur_seg = seg_list->back();
    int bi_idx = (int)bi_list.size() - 1;
    while (bi_idx >= 0) {
        LineT* bi = bi_list[bi_idx];
        if (bi->seg_idx != -1 && bi->idx < last_sure_seg_start_bi_idx) break;
        if (bi->idx > cur_seg->end_bi->idx) { bi->set_seg_idx(cur_seg->idx + 1); bi_idx -= 1; continue; }
        if (bi->idx < cur_seg->start_bi->idx) cur_seg = cur_seg->pre;
        bi->set_seg_idx(cur_seg->idx);
        bi_idx -= 1;
    }
    last_sure_seg_start_bi_idx = -1;
    CSeg<LineT>* seg = seg_list->back();
    while (seg) {
        if (seg->is_sure) { last_sure_seg_start_bi_idx = seg->start_bi->idx; break; }
        seg = seg->pre;
    }
    return last_sure_seg_start_bi_idx;
}

}  // namespace chan
