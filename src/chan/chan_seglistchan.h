#pragma once
// ============================================================
// chan_seglistchan：特征序列法线段列表实现（对应 CSegListChan），模板
// ============================================================
#include "chan_seglist.h"

namespace chan {

template<typename SubT>
void CSegListChan<SubT>::do_init() {
    while (!this->lst.empty() && !this->lst.back()->is_sure) {
        CSeg<SubT>* seg = this->lst.back();
        for (SubT* bi : seg->bi_list) bi->parent_seg = nullptr;
        if (seg->pre) seg->pre->next = nullptr;
        this->lst.pop_back();
    }
    if (!this->lst.empty()) {
        if (!this->lst.back()->eigen_fx->ele[2]->lst.back()->is_sure) {
            this->lst.pop_back();
        }
    }
}

template<typename SubT>
void CSegListChan<SubT>::update(std::vector<SubT*>& bi_lst) {
    do_init();
    if (this->lst.empty()) cal_seg_sure(bi_lst, 0);
    else cal_seg_sure(bi_lst, this->lst.back()->end_bi->idx + 1);
    this->collect_left_seg(bi_lst);
}

template<typename SubT>
void CSegListChan<SubT>::cal_seg_sure(std::vector<SubT*>& bi_lst, int begin_idx) {
    CEigenFX<SubT> up_eigen(BiDir::Up, true, this->lv);
    CEigenFX<SubT> down_eigen(BiDir::Down, true, this->lv);
    int last_seg_dir = this->lst.empty() ? -1 : (int)this->lst.back()->dir;   // -1=None, 0=Up, 1=Down
    for (size_t i = (size_t)begin_idx; i < bi_lst.size(); ++i) {
        SubT* bi = bi_lst[i];
        CEigenFX<SubT>* fx_eigen = nullptr;
        if (bi->is_down() && last_seg_dir != 0) {
            if (up_eigen.add(bi)) fx_eigen = &up_eigen;
        } else if (bi->is_up() && last_seg_dir != 1) {
            if (down_eigen.add(bi)) fx_eigen = &down_eigen;
        }
        if (this->lst.empty()) {
            if (up_eigen.ele[1] != nullptr && bi->is_down()) {
                last_seg_dir = 1;
                down_eigen.clear();
            } else if (down_eigen.ele[1] != nullptr && bi->is_up()) {
                up_eigen.clear();
                last_seg_dir = 0;
            }
            if (up_eigen.ele[1] == nullptr && last_seg_dir == 1 && bi->dir == BiDir::Down) {
                last_seg_dir = -1;
            } else if (down_eigen.ele[1] == nullptr && last_seg_dir == 0 && bi->dir == BiDir::Up) {
                last_seg_dir = -1;
            }
        }
        if (fx_eigen) {
            treat_fx_eigen(fx_eigen, bi_lst);
            break;
        }
    }
}

template<typename SubT>
void CSegListChan<SubT>::treat_fx_eigen(CEigenFX<SubT>* fx_eigen, std::vector<SubT*>& bi_lst) {
    int test = fx_eigen->can_be_end(bi_lst);
    int end_bi_idx = fx_eigen->get_peak_bi_idx();
    if (test == 1 || test == 0) {
        bool is_true = (test != 0);
        if (!this->add_new_seg(bi_lst, end_bi_idx, is_true && fx_eigen->all_bi_is_sure(), -1, true, "normal")) {
            cal_seg_sure(bi_lst, end_bi_idx + 1);
            return;
        }
        this->lst.back()->eigen_fx = fx_eigen;
        if (is_true) cal_seg_sure(bi_lst, end_bi_idx + 1);
    } else {
        cal_seg_sure(bi_lst, fx_eigen->lst[1]->idx);
    }
}

}  // namespace chan
