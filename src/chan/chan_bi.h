#pragma once
// ============================================================
// chan_bi：笔（对应 CBi）
// ============================================================
#include "chan_common.h"
#include "chan_klc.h"
#include "chan_klu.h"
#include "chan_config.h"

namespace chan {

template<typename LineT> class CSeg;
template<typename LineT> class CBS_Point;

class CBi {
public:
    KLine* begin_klc = nullptr;
    KLine* end_klc = nullptr;
    BiDir dir = BiDir::Up;
    int idx = 0;
    BiType type = BiType::Strict;
    bool is_sure = false;
    bool used_to_be_sure = false;
    std::vector<KLine*> sure_end;
    int seg_idx = -1;
    CSeg<CBi>* parent_seg = nullptr;
    CBS_Point<CBi>* bsp = nullptr;
    CBi* pre = nullptr;
    CBi* next = nullptr;

    CBi(KLine* b, KLine* e, int i, bool sure);

    bool is_used_to_be_sure() const { return is_sure || used_to_be_sure; }
    BiDir parent_seg_dir() const;
    int parent_seg_idx() const;
    bool parent_seg_bi_cnt_ge3() const;
    bool is_down() const { return dir == BiDir::Down; }
    bool is_up() const { return dir == BiDir::Up; }

    void set(KLine* b, KLine* e);
    void check();

    float get_begin_val() const { return is_up() ? begin_klc->low : begin_klc->high; }
    float get_end_val() const { return is_up() ? end_klc->high : end_klc->low; }
    KLineUnit* get_begin_klu() const;
    KLineUnit* get_end_klu() const;

    float amp() const { return std::fabs(get_end_val() - get_begin_val()); }
    int get_klu_cnt() const { return get_end_klu()->idx - get_begin_klu()->idx + 1; }
    int get_klc_cnt() const { return end_klc->idx - begin_klc->idx + 1; }

    float _high() const { return is_up() ? end_klc->high : begin_klc->high; }
    float _low() const { return is_up() ? begin_klc->low : end_klc->low; }

    void set_seg_idx(int i) { seg_idx = i; }

    void append_sure_end(KLine* klc) { sure_end.push_back(klc); }
    void update_new_end(KLine* new_klc);
    void update_virtual_end(KLine* new_klc);
    void restore_from_virtual_end(KLine* sure_end_klc);

    std::vector<KLine*> klc_lst() const;
    std::vector<KLine*> klc_lst_re() const;

    // 背驰度量：使用 KLineUnit::macd（由外部 indicator::CalcMACD 注入）
    float cal_macd_metric(MacdAlgo algo, bool is_reverse) const;
};

}  // namespace chan
