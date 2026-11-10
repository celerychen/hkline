#include "chan.h"
#include "chan_klinelist.h"

#include <cmath>

namespace chan {

Chan::Chan(const ChanConfig& cfg) : config(cfg) {}

// 按 chan.py CMACD 口径计算 MACD 柱值（2*(DIF-DEA)）
static std::vector<float> calc_macd(const KLineSeries& bars, int fast, int slow, int signal) {
    std::vector<float> macd;
    macd.reserve(bars.size());
    float fast_ema = 0, slow_ema = 0, dea = 0;
    for (size_t i = 0; i < bars.size(); ++i) {
        float value = bars[i].close;
        if (i == 0) {
            fast_ema = value;
            slow_ema = value;
            dea = 0;
        } else {
            fast_ema = (2 * value + (fast - 1) * fast_ema) / (fast + 1);
            slow_ema = (2 * value + (slow - 1) * slow_ema) / (slow + 1);
            float dif = fast_ema - slow_ema;
            dea = (2 * dif + (signal - 1) * dea) / (signal + 1);
        }
        float dif = fast_ema - slow_ema;
        macd.push_back(2 * (dif - dea));
    }
    return macd;
}

ChanResult Chan::compute(const KLineSeries& bars) {
    return compute(bars, calc_macd(bars, 12, 26, 9));
}

ChanResult Chan::compute(const KLineSeries& bars, const std::vector<float>& macd) {
    KLineList kl_list(KLType::KDay, config);

    for (size_t i = 0; i < bars.size(); ++i) {
        const Bar& bar = bars[i];
        int64_t t = bar.time;
        int y, m, d, h = 0, mi = 0;
        if (t > 100000000LL) {              // YYYYMMDDHHMM（12 位，分钟线）
            y  = (int)(t / 100000000LL);
            m  = (int)((t / 1000000LL) % 100);
            d  = (int)((t / 10000LL) % 100);
            h  = (int)((t / 100LL) % 100);
            mi = (int)(t % 100);
        } else {                            // YYYYMMDD（8 位，日线）
            y = (int)(t / 10000);
            m = (int)((t / 100) % 100);
            d = (int)(t % 100);
        }
        CTime ctime(y, m, d, h, mi);
        KLineUnit* klu = new KLineUnit(ctime, bar.open, bar.high, bar.low, bar.close, true);
        klu->macd = (i < macd.size()) ? macd[i] : 0.0f;
        klu->idx = (int)i;
        klu->kl_type = KLType::KDay;
        kl_list.add_single_klu(klu);
    }
    kl_list.finish();

    ChanResult res;
    for (CBi* bi : kl_list.bi_list.bi_list) {
        ChanResult::BiInfo info;
        info.idx = bi->idx;
        info.dir = (bi->is_up() ? 0 : 1);
        info.begin_klc = bi->begin_klc->idx;
        info.end_klc = bi->end_klc->idx;
        info.begin_klu = bi->get_begin_klu()->idx;
        info.end_klu = bi->get_end_klu()->idx;
        info.is_sure = bi->is_sure;
        info.begin_val = bi->get_begin_val();
        info.end_val = bi->get_end_val();
        res.bi_list.push_back(info);
    }
    for (CSeg<CBi>* seg : kl_list.seg_list->lst) {
        ChanResult::SegInfo info;
        info.idx = seg->idx;
        info.dir = (seg->is_up() ? 0 : 1);
        info.start_bi = seg->start_bi->idx;
        info.end_bi = seg->end_bi->idx;
        info.begin_klu = seg->get_begin_klu()->idx;
        info.end_klu = seg->get_end_klu()->idx;
        info.is_sure = seg->is_sure;
        info.begin_val = seg->get_begin_val();
        info.end_val = seg->get_end_val();
        res.seg_list.push_back(info);
    }
    for (CSeg<CSeg<CBi>>* seg : kl_list.segseg_list->lst) {
        ChanResult::SegInfo info;
        info.idx = seg->idx;
        info.dir = (seg->is_up() ? 0 : 1);
        info.start_bi = seg->start_bi->idx;
        info.end_bi = seg->end_bi->idx;
        info.begin_klu = seg->get_begin_klu()->idx;
        info.end_klu = seg->get_end_klu()->idx;
        info.is_sure = seg->is_sure;
        res.segseg_list.push_back(info);
    }
    for (size_t i = 0; i < kl_list.zs_list->zs_lst.size(); ++i) {
        CZS<CBi>* zs = kl_list.zs_list->zs_lst[i];
        ChanResult::ZSInfo info;
        info.idx = (int)i;
        info.begin_bi = zs->begin_bi->idx;
        info.end_bi = zs->end_bi->idx;
        info.begin_klu = zs->begin_bi->get_begin_klu()->idx;
        info.end_klu = zs->end_bi->get_end_klu()->idx;
        info.low = zs->low;
        info.high = zs->high;
        info.peak_low = zs->peak_low;
        info.peak_high = zs->peak_high;
        info.is_sure = zs->is_sure;
        info.is_one_bi = zs->is_one_bi_zs();
        for (CZS<CBi>* sub : zs->sub_zs_lst) {
            ChanResult::ZSInfo::SubZS s;
            s.begin_klu = sub->begin_bi->get_begin_klu()->idx;
            s.end_klu = sub->end_bi->get_end_klu()->idx;
            s.low = sub->low;
            s.high = sub->high;
            s.is_sure = sub->is_sure;
            info.sub_zs.push_back(s);
        }
        res.zs_list.push_back(info);
    }
    for (size_t i = 0; i < kl_list.segzs_list->zs_lst.size(); ++i) {
        CZS<CSeg<CBi>>* zs = kl_list.segzs_list->zs_lst[i];
        ChanResult::ZSInfo info;
        info.idx = (int)i;
        info.begin_bi = zs->begin_bi->idx;
        info.end_bi = zs->end_bi->idx;
        info.begin_klu = zs->begin_bi->get_begin_klu()->idx;
        info.end_klu = zs->end_bi->get_end_klu()->idx;
        info.low = zs->low;
        info.high = zs->high;
        info.is_sure = zs->is_sure;
        info.is_one_bi = zs->is_one_bi_zs();
        for (CZS<CSeg<CBi>>* sub : zs->sub_zs_lst) {
            ChanResult::ZSInfo::SubZS s;
            s.begin_klu = sub->begin_bi->get_begin_klu()->idx;
            s.end_klu = sub->end_bi->get_end_klu()->idx;
            s.low = sub->low;
            s.high = sub->high;
            s.is_sure = sub->is_sure;
            info.sub_zs.push_back(s);
        }
        res.segzs_list.push_back(info);
    }
    for (CBS_Point<CBi>* bsp : kl_list.bs_point_lst->get_sorted_bsp_list()) {
        ChanResult::BspInfo info;
        info.bi_idx = bsp->bi->idx;
        info.is_buy = bsp->is_buy;
        info.type = bsp->type2str();
        info.klu_idx = bsp->klu->idx;
        info.price = bsp->bi->get_end_val();
        res.bsp_list.push_back(info);
    }
    for (CBS_Point<CSeg<CBi>>* bsp : kl_list.seg_bs_point_lst->get_sorted_bsp_list()) {
        ChanResult::BspInfo info;
        info.bi_idx = bsp->bi->idx;
        info.is_buy = bsp->is_buy;
        info.type = bsp->type2str();
        info.klu_idx = bsp->klu->idx;
        info.price = bsp->bi->get_end_val();
        res.segbsp_list.push_back(info);
    }
    return res;
}

}  // namespace chan
