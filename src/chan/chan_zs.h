#pragma once
// ============================================================
// chan_zs：中枢（对应 CZS<LINE_TYPE>），模板参数为 笔 或 线段
// ============================================================
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "chan_bi.h"
#include "chan_common.h"
#include "chan_config.h"
#include "chan_klu.h"
#include "chan_seg.h"

namespace chan {

template<typename LineT>
class CZS {
public:
    bool is_sure = true;
    std::vector<CZS<LineT>*> sub_zs_lst;
    KLineUnit* begin = nullptr;
    LineT* begin_bi = nullptr;
    KLineUnit* end = nullptr;
    LineT* end_bi = nullptr;
    float low = 0, high = 0, mid = 0;
    float peak_high = 0, peak_low = 0;
    LineT* bi_in = nullptr;
    LineT* bi_out = nullptr;
    std::vector<LineT*> bi_lst;

    explicit CZS(bool sure = true) : is_sure(sure) {}
    CZS(const std::vector<LineT*>& lst, bool sure) : is_sure(sure) { init_from_lst(lst); }

    void init_from_lst(const std::vector<LineT*>& lst) {
        begin = lst[0]->get_begin_klu();
        begin_bi = lst[0];
        update_zs_range(lst);
        peak_high = -1e30f;
        peak_low = 1e30f;
        for (LineT* item : lst) update_zs_end(item);
    }

    void update_zs_range(const std::vector<LineT*>& lst) {
        low = lst[0]->_low();
        high = lst[0]->_high();
        for (LineT* bi : lst) { low = std::max(low, bi->_low()); high = std::min(high, bi->_high()); }
        mid = (low + high) / 2;
    }

    void update_zs_end(LineT* item) {
        end = item->get_end_klu();
        end_bi = item;
        if (item->_low() < peak_low) peak_low = item->_low();
        if (item->_high() > peak_high) peak_high = item->_high();
    }

    bool is_one_bi_zs() const { return begin_bi->idx == end_bi->idx; }

    bool combine(CZS<LineT>* zs2, const std::string& mode) {
        if (zs2->is_one_bi_zs()) return false;
        if (begin_bi->seg_idx != zs2->begin_bi->seg_idx) return false;
        if (mode == "zs") {
            if (!has_overlap(low, high, zs2->low, zs2->high, true)) return false;
            do_combine(zs2);
            return true;
        } else if (mode == "peak") {
            if (has_overlap(peak_low, peak_high, zs2->peak_low, zs2->peak_high)) {
                do_combine(zs2);
                return true;
            }
            return false;
        }
        throw CChanException("unsupport zs combine mode", ErrCode::ParaError);
    }

    void do_combine(CZS<LineT>* zs2) {
        if (sub_zs_lst.empty()) sub_zs_lst.push_back(make_copy());
        sub_zs_lst.push_back(zs2);
        low = std::min(low, zs2->low);
        high = std::max(high, zs2->high);
        peak_low = std::min(peak_low, zs2->peak_low);
        peak_high = std::max(peak_high, zs2->peak_high);
        end = zs2->end;
        bi_out = zs2->bi_out;
        end_bi = zs2->end_bi;
    }

    bool try_add_to_end(LineT* item) {
        if (!in_range(item)) return false;
        if (is_one_bi_zs()) {
            std::vector<LineT*> lst;
            lst.push_back(begin_bi);
            lst.push_back(item);
            update_zs_range(lst);
        }
        update_zs_end(item);
        return true;
    }

    bool in_range(LineT* item) const { return has_overlap(low, high, item->_low(), item->_high()); }

    bool is_inside(CSeg<LineT>* seg) const {
        return seg->start_bi->idx <= begin_bi->idx && begin_bi->idx <= seg->end_bi->idx;
    }

    std::pair<bool, float> is_divergence(const PointConfig& config, LineT* out_bi_param = nullptr) {
        if (!end_bi_break(out_bi_param)) return std::make_pair(false, 0.0f);
        float in_metric = get_bi_in()->cal_macd_metric(config.macd_algo, false);
        float out_metric;
        if (out_bi_param == nullptr) out_metric = get_bi_out()->cal_macd_metric(config.macd_algo, true);
        else out_metric = out_bi_param->cal_macd_metric(config.macd_algo, true);
        if (config.divergence_rate > 100) return std::make_pair(true, out_metric / in_metric);
        return std::make_pair(out_metric <= config.divergence_rate * in_metric, out_metric / in_metric);
    }

    void init_from_zs(CZS<LineT>* zs) {
        begin = zs->begin;
        end = zs->end;
        low = zs->low;
        high = zs->high;
        peak_high = zs->peak_high;
        peak_low = zs->peak_low;
        begin_bi = zs->begin_bi;
        end_bi = zs->end_bi;
        bi_in = zs->bi_in;
        bi_out = zs->bi_out;
    }

    CZS<LineT>* make_copy() {
        CZS<LineT>* c = new CZS<LineT>(is_sure);
        c->init_from_zs(this);
        return c;
    }

    bool end_bi_break(LineT* end_bi_param = nullptr) const {
        LineT* eb = end_bi_param ? end_bi_param : bi_out;
        return (eb->is_down() && eb->_low() < low) || (eb->is_up() && eb->_high() > high);
    }

    std::pair<bool, float> out_bi_is_peak(int end_bi_idx) {
        if (bi_out == nullptr) return std::make_pair(false, 0.0f);
        float peak_rate = 1e30f;
        for (LineT* bi : bi_lst) {
            if (bi->idx > end_bi_idx) break;
            if ((bi_out->is_down() && bi->_low() < bi_out->_low()) ||
                (bi_out->is_up() && bi->_high() > bi_out->_high())) return std::make_pair(false, 0.0f);
            float r = std::fabs(bi->get_end_val() - bi_out->get_end_val()) / bi_out->get_end_val();
            if (r < peak_rate) peak_rate = r;
        }
        return std::make_pair(true, peak_rate);
    }

    LineT* get_bi_in() const { return bi_in; }
    LineT* get_bi_out() const { return bi_out; }
    void set_bi_in(LineT* bi) { bi_in = bi; }
    void set_bi_out(LineT* bi) { bi_out = bi; }
    void set_bi_lst(const std::vector<LineT*>& lst) { bi_lst = lst; }
};

}  // namespace chan
