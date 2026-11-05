#pragma once
// ============================================================
// chan_eigenfx：特征序列分形（对应 CEigenFX），模板参数为 笔 或 线段
// can_be_end 返回值约定：1=true / 0=none(不确定) / -1=false
// ============================================================
#include <vector>

#include "chan_common.h"
#include "chan_eigen.h"

namespace chan {

template<typename LineT>
class CEigenFX {
public:
    SegType lv;
    BiDir dir;
    std::vector<CEigen<LineT>*> ele;
    std::vector<LineT*> lst;
    bool exclude_included;
    KLineDir kl_dir;
    LineT* last_evidence_bi = nullptr;
    bool last_evidence_bi_is_sure = false;
    bool actual_break_flag = true;

    CEigenFX(BiDir d, bool excl = true, SegType l = SegType::Bi)
        : lv(l), dir(d), exclude_included(excl),
          kl_dir(d == BiDir::Up ? KLineDir::Up : KLineDir::Down) {
        ele = {nullptr, nullptr, nullptr};
    }

    bool is_down() const { return dir == BiDir::Down; }
    bool is_up() const { return dir == BiDir::Up; }

    bool treat_first_ele(LineT* bi) {
        ele[0] = new CEigen<LineT>(bi, kl_dir);
        return false;
    }
    bool treat_second_ele(LineT* bi) {
        KLineDir combine_dir = ele[0]->try_add(bi, exclude_included);
        if (combine_dir != KLineDir::Combine) {
            ele[1] = new CEigen<LineT>(bi, kl_dir);
            if ((is_up() && ele[1]->high < ele[0]->high) ||
                (is_down() && ele[1]->low > ele[0]->low))
                return reset();
        }
        return false;
    }
    bool treat_third_ele(LineT* bi) {
        last_evidence_bi = bi;
        last_evidence_bi_is_sure = bi->is_used_to_be_sure();
        int allow_top_equal = exclude_included ? (bi->is_down() ? 1 : -1) : 0;
        KLineDir combine_dir = ele[1]->try_add(bi, false, allow_top_equal);
        if (combine_dir == KLineDir::Combine) return false;
        ele[2] = new CEigen<LineT>(bi, combine_dir);
        if (!actual_break()) return reset();
        ele[1]->update_fx_ele(ele[0], ele[2], exclude_included, allow_top_equal);
        FxType fx = ele[1]->fx;
        bool is_fx = (is_up() && fx == FxType::Top) || (is_down() && fx == FxType::Bottom);
        return is_fx ? true : reset();
    }
    bool add(LineT* bi) {
        lst.push_back(bi);
        if (ele[0] == nullptr) return treat_first_ele(bi);
        if (ele[1] == nullptr) return treat_second_ele(bi);
        if (ele[2] == nullptr) return treat_third_ele(bi);
        throw CChanException("特征序列3个都找齐了还没处理", ErrCode::SegEigenErr);
    }

    bool reset() {
        std::vector<LineT*> tmp(lst.begin() + 1, lst.end());
        if (exclude_included) {
            clear();
            for (LineT* b : tmp) if (add(b)) return true;
        } else {
            int ele2_begin_idx = ele[1]->lst[0]->idx;
            ele[0] = ele[1];
            ele[1] = ele[2];
            ele[2] = nullptr;
            lst.clear();
            for (LineT* b : tmp) if (b->idx >= ele2_begin_idx) lst.push_back(b);
        }
        return false;
    }

    int can_be_end(std::vector<LineT*>& bi_lst) {
        if (ele[1]->gap) {
            int end_bi_idx = get_peak_bi_idx();
            float thred_value = bi_lst[end_bi_idx]->get_end_val();
            float break_thred = is_up() ? ele[0]->low : ele[0]->high;
            return find_revert_fx(bi_lst, end_bi_idx + 2, thred_value, break_thred);
        } else {
            if (!actual_break_flag) return 0;
            return 1;
        }
    }

    int get_peak_bi_idx() const { return ele[1]->get_peak_bi_idx(); }

    bool all_bi_is_sure() {
        for (LineT* b : lst) if (!b->is_used_to_be_sure()) return false;
        return last_evidence_bi_is_sure;
    }

    void clear() {
        ele = {nullptr, nullptr, nullptr};
        lst.clear();
    }

    bool actual_break() {
        if (!exclude_included) return true;
        if ((is_up() && ele[2]->low < ele[1]->lst.back()->_low()) ||
            (is_down() && ele[2]->high > ele[1]->lst.back()->_high())) return true;
        LineT* ele2_bi = ele[2]->lst[0];
        if (ele2_bi->next && ele2_bi->next->next) {
            if (ele2_bi->is_down()) {
                if (ele2_bi->next->next->_low() < ele2_bi->_low()) {
                    last_evidence_bi = ele2_bi->next->next;
                    last_evidence_bi_is_sure = ele2_bi->next->next->is_used_to_be_sure();
                    return true;
                } else if (!ele2_bi->next->next->is_used_to_be_sure() || ele2_bi->next->next->next == nullptr) {
                    actual_break_flag = false;
                    return true;
                }
            } else if (ele2_bi->is_up()) {
                if (ele2_bi->next->next->_high() > ele2_bi->_high()) {
                    last_evidence_bi = ele2_bi->next->next;
                    last_evidence_bi_is_sure = ele2_bi->next->next->is_used_to_be_sure();
                    return true;
                } else if (!ele2_bi->next->next->is_used_to_be_sure() || ele2_bi->next->next->next == nullptr) {
                    actual_break_flag = false;
                    return true;
                }
            }
        } else {
            if (ele2_bi->next) {
                if ((is_up() && ele2_bi->next->_high() > ele[1]->high) ||
                    (is_down() && ele2_bi->next->_low() < ele[1]->low)) {
                    // 保持
                } else {
                    actual_break_flag = false;
                    return true;
                }
            } else {
                actual_break_flag = false;
                return true;
            }
        }
        return false;
    }

    int find_revert_fx(std::vector<LineT*>& bi_list, int begin_idx, float thred_value, float break_thred) {
        const bool common_combine = false;
        (void)thred_value; (void)break_thred;
        BiDir first_bi_dir = bi_list[begin_idx]->dir;
        CEigenFX<LineT> egien_fx(revert_bi_dir(first_bi_dir), !common_combine, lv);
        for (size_t k = (size_t)begin_idx; k < bi_list.size(); k += 2) {
            LineT* bi = bi_list[k];
            if (egien_fx.add(bi)) {
                if (common_combine) return 1;
                while (true) {
                    int test = egien_fx.can_be_end(bi_list);
                    if (!egien_fx.actual_break_flag) test = 0;
                    if (test == 1 || test == 0) {
                        last_evidence_bi = egien_fx.ele[2]->lst.back();
                        if (test == 1)
                            last_evidence_bi_is_sure = last_evidence_bi->is_used_to_be_sure() && egien_fx.last_evidence_bi_is_sure;
                        return test;
                    }
                    if (!egien_fx.reset()) break;
                }
            }
        }
        return 0;
    }
};

}  // namespace chan
