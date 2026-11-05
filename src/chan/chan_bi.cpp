#include "chan_bi.h"
#include "chan_seg.h"
#include <cmath>

namespace chan {

CBi::CBi(KLine* b, KLine* e, int i, bool sure) : idx(i) {
    set(b, e);
    is_sure = sure;
    used_to_be_sure = sure;
}

void CBi::set(KLine* b, KLine* e) {
    begin_klc = b;
    end_klc = e;
    if (b->fx == FxType::Bottom) dir = BiDir::Up;
    else if (b->fx == FxType::Top) dir = BiDir::Down;
    else throw CChanException("ERROR DIRECTION when creating bi", ErrCode::BiErr);
    check();
}

void CBi::check() {
    bool ok = is_down() ? (begin_klc->high > end_klc->low) : (begin_klc->low < end_klc->high);
    if (!ok) throw CChanException("笔的方向和收尾位置不一致!", ErrCode::BiErr);
}

BiDir CBi::parent_seg_dir() const {
    return parent_seg ? parent_seg->dir : BiDir::Up;
}

int CBi::parent_seg_idx() const {
    return parent_seg ? parent_seg->idx : -1;
}

bool CBi::parent_seg_bi_cnt_ge3() const {
    return parent_seg != nullptr && parent_seg->bi_list.size() >= 3;
}

KLineUnit* CBi::get_begin_klu() const {
    return is_up() ? begin_klc->get_peak_klu(false) : begin_klc->get_peak_klu(true);
}

KLineUnit* CBi::get_end_klu() const {
    return is_up() ? end_klc->get_peak_klu(true) : end_klc->get_peak_klu(false);
}

void CBi::update_new_end(KLine* new_klc) {
    end_klc = new_klc;
    check();
}

void CBi::update_virtual_end(KLine* new_klc) {
    append_sure_end(end_klc);
    update_new_end(new_klc);
    used_to_be_sure = is_sure;
    is_sure = false;
}

void CBi::restore_from_virtual_end(KLine* sure_end_klc) {
    is_sure = true;
    used_to_be_sure = true;
    update_new_end(sure_end_klc);
    sure_end.clear();
}

std::vector<KLine*> CBi::klc_lst() const {
    std::vector<KLine*> res;
    KLine* k = begin_klc;
    while (true) {
        res.push_back(k);
        k = k->get_next_klc();
        if (k == nullptr || k->idx > end_klc->idx) break;
    }
    return res;
}

std::vector<KLine*> CBi::klc_lst_re() const {
    std::vector<KLine*> res;
    KLine* k = end_klc;
    while (true) {
        res.push_back(k);
        k = k->get_pre();
        if (k == nullptr || k->idx < begin_klc->idx) break;
    }
    return res;
}

// ---- 背驰度量（对齐 CBi 的 Cal_MACD_* 系列）----

static float bi_macd_half_obverse(const CBi* bi) {
    float s = 1e-7f;
    KLineUnit* begin_klu = bi->get_begin_klu();
    float peak_macd = begin_klu->macd;
    for (KLine* klc : bi->klc_lst()) {
        bool brk = false;
        for (KLineUnit* klu : klc->lst) {
            if (klu->idx < begin_klu->idx) continue;
            if (klu->macd * peak_macd > 0) s += std::fabs(klu->macd);
            else { brk = true; break; }
        }
        if (brk) break;
    }
    return s;
}

static float bi_macd_half_reverse(const CBi* bi) {
    float s = 1e-7f;
    KLineUnit* begin_klu = bi->get_end_klu();
    float peak_macd = begin_klu->macd;
    for (KLine* klc : bi->klc_lst_re()) {
        bool brk = false;
        for (auto it = klc->lst.rbegin(); it != klc->lst.rend(); ++it) {
            KLineUnit* klu = *it;
            if (klu->idx > begin_klu->idx) continue;
            if (klu->macd * peak_macd > 0) s += std::fabs(klu->macd);
            else { brk = true; break; }
        }
        if (brk) break;
    }
    return s;
}

static float bi_macd_peak(const CBi* bi) {
    float peak = 1e-7f;
    for (KLine* klc : bi->klc_lst()) {
        for (KLineUnit* klu : klc->lst) {
            if (std::fabs(klu->macd) > peak) {
                if (bi->is_down() && klu->macd < 0) peak = std::fabs(klu->macd);
                else if (bi->is_up() && klu->macd > 0) peak = std::fabs(klu->macd);
            }
        }
    }
    return peak;
}

static float bi_macd_area(const CBi* bi) {
    float s = 1e-7f;
    KLineUnit* begin_klu = bi->get_begin_klu();
    KLineUnit* end_klu = bi->get_end_klu();
    for (KLine* klc : bi->klc_lst()) {
        for (KLineUnit* klu : klc->lst) {
            if (klu->idx < begin_klu->idx || klu->idx > end_klu->idx) continue;
            if ((bi->is_down() && klu->macd < 0) || (bi->is_up() && klu->macd > 0))
                s += std::fabs(klu->macd);
        }
    }
    return s;
}

static float bi_macd_slope(const CBi* bi) {
    KLineUnit* begin_klu = bi->get_begin_klu();
    KLineUnit* end_klu = bi->get_end_klu();
    int span = end_klu->idx - begin_klu->idx + 1;
    if (bi->is_up()) return (end_klu->high - begin_klu->low) / end_klu->high / span;
    return (begin_klu->high - end_klu->low) / begin_klu->high / span;
}

static float bi_macd_amp(const CBi* bi) {
    KLineUnit* begin_klu = bi->get_begin_klu();
    KLineUnit* end_klu = bi->get_end_klu();
    if (bi->is_down()) return (begin_klu->high - end_klu->low) / begin_klu->high;
    return (end_klu->high - begin_klu->low) / begin_klu->low;
}

float CBi::cal_macd_metric(MacdAlgo algo, bool is_reverse) const {
    switch (algo) {
        case MacdAlgo::Area:     return is_reverse ? bi_macd_half_reverse(this) : bi_macd_half_obverse(this);
        case MacdAlgo::Peak:     return bi_macd_peak(this);
        case MacdAlgo::FullArea: return bi_macd_area(this);
        case MacdAlgo::Slope:    return bi_macd_slope(this);
        case MacdAlgo::Amp:      return bi_macd_amp(this);
    }
    throw CChanException("unsupport macd_algo", ErrCode::ParaError);
}

}  // namespace chan
