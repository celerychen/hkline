#pragma once
// ============================================================
// chan_seg：线段（对应 CSeg<LINE_TYPE>），模板同时服务"笔的线段"和"线段的线段"
// ============================================================
#include <string>
#include <vector>

#include "chan_bi.h"
#include "chan_common.h"
#include "chan_eigenfx.h"

namespace chan {

template<typename LineT> class CZS;

template<typename LineT>
class CSeg {
public:
    int idx = 0;
    LineT* start_bi = nullptr;
    LineT* end_bi = nullptr;
    bool is_sure = true;
    bool used_to_be_sure = true;
    BiDir dir;
    std::vector<CZS<LineT>*> zs_lst;
    CEigenFX<LineT>* eigen_fx = nullptr;
    int seg_idx = -1;
    void* parent_seg = nullptr;
    CSeg<LineT>* pre = nullptr;
    CSeg<LineT>* next = nullptr;
    void* bsp = nullptr;                    // CBS_Point<LineT>*
    std::vector<LineT*> bi_list;
    std::string reason;
    bool ele_inside_is_sure = false;

    CSeg(int i, LineT* s, LineT* e, bool sure = true, int seg_dir = -1, const std::string& r = "normal")
        : idx(i), start_bi(s), end_bi(e), is_sure(sure), used_to_be_sure(sure),
          dir(seg_dir == 0 ? BiDir::Up : (seg_dir == 1 ? BiDir::Down : e->dir)), reason(r) {
        if (e->idx - s->idx < 2) is_sure = false;
        check();
    }

    void check() {
        if (!is_sure) return;
        if (is_down()) {
            if (start_bi->get_begin_val() < end_bi->get_end_val())
                throw CChanException("下降线段起始点应高于结束点!", ErrCode::SegEndValueErr);
        } else if (start_bi->get_begin_val() > end_bi->get_end_val()) {
            throw CChanException("上升线段起始点应低于结束点!", ErrCode::SegEndValueErr);
        }
        if (end_bi->idx - start_bi->idx < 2)
            throw CChanException("线段长度不能小于2!", ErrCode::SegLenErr);
    }

    bool is_down() const { return dir == BiDir::Down; }
    bool is_up() const { return dir == BiDir::Up; }
    bool is_used_to_be_sure() const { return is_sure || used_to_be_sure; }
    BiDir parent_seg_dir() const {
        return parent_seg ? reinterpret_cast<CSeg<CSeg<LineT>>*>(parent_seg)->dir : BiDir::Up;
    }
    int parent_seg_idx() const {
        return parent_seg ? reinterpret_cast<CSeg<CSeg<LineT>>*>(parent_seg)->idx : -1;
    }
    bool parent_seg_bi_cnt_ge3() const {
        return parent_seg != nullptr && reinterpret_cast<CSeg<CSeg<LineT>>*>(parent_seg)->bi_list.size() >= 3;
    }

    void set_seg_idx(int i) { seg_idx = i; }
    void add_zs(CZS<LineT>* zs) { zs_lst.insert(zs_lst.begin(), zs); }
    void clear_zs_lst() { zs_lst.clear(); }

    float get_begin_val() const { return start_bi->get_begin_val(); }
    float get_end_val() const { return end_bi->get_end_val(); }
    float amp() const { return std::fabs(get_end_val() - get_begin_val()); }
    int cal_bi_cnt() const { return end_bi->idx - start_bi->idx + 1; }

    float _low() const { return is_down() ? end_bi->get_end_klu()->low : start_bi->get_begin_klu()->low; }
    float _high() const { return is_up() ? end_bi->get_end_klu()->high : start_bi->get_begin_klu()->high; }

    KLineUnit* get_end_klu() const { return end_bi->get_end_klu(); }
    KLineUnit* get_begin_klu() const { return start_bi->get_begin_klu(); }
    int get_klu_cnt() const { return get_end_klu()->idx - get_begin_klu()->idx + 1; }

    // 线段背驰度量（对应 CSeg.cal_macd_metric）
    float cal_macd_metric(MacdAlgo algo, bool is_reverse) const {
        (void)is_reverse;
        if (algo == MacdAlgo::Slope) return cal_macd_slope();
        if (algo == MacdAlgo::Amp) return cal_macd_amp();
        throw CChanException("unsupport macd_algo of Seg", ErrCode::ParaError);
    }
    float cal_macd_slope() const {
        KLineUnit* b = get_begin_klu();
        KLineUnit* e = get_end_klu();
        int span = e->idx - b->idx + 1;
        if (is_up()) return (e->high - b->low) / e->high / span;
        return (b->high - e->low) / b->high / span;
    }
    float cal_macd_amp() const {
        KLineUnit* b = get_begin_klu();
        KLineUnit* e = get_end_klu();
        if (is_down()) return (b->high - e->low) / b->high;
        return (e->high - b->low) / b->low;
    }

    void update_bi_list(std::vector<LineT*>& bi_lst, int idx1, int idx2) {
        for (int i = idx1; i <= idx2; ++i) {
            bi_lst[i]->parent_seg = this;
            bi_list.push_back(bi_lst[i]);
        }
    }

    CZS<LineT>* get_first_multi_bi_zs() {
        for (auto* zs : zs_lst) if (!zs->is_one_bi_zs()) return zs;
        return nullptr;
    }
    std::vector<CZS<LineT>*> get_multi_bi_zs_lst() {
        std::vector<CZS<LineT>*> res;
        for (auto* zs : zs_lst) if (!zs->is_one_bi_zs()) res.push_back(zs);
        return res;
    }
    CZS<LineT>* get_final_multi_bi_zs() {
        for (int i = (int)zs_lst.size() - 1; i >= 0; --i)
            if (!zs_lst[i]->is_one_bi_zs()) return zs_lst[i];
        return nullptr;
    }
    int get_multi_bi_zs_cnt() {
        int c = 0;
        for (auto* zs : zs_lst) if (!zs->is_one_bi_zs()) ++c;
        return c;
    }
};

}  // namespace chan
