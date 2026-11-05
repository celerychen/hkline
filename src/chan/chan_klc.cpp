#include "chan_klc.h"

namespace chan {

float KLine::get_klu_max_high() const {
    float m = lst[0]->high;
    for (auto* u : lst) m = std::max(m, u->high);
    return m;
}

float KLine::get_klu_min_low() const {
    float m = lst[0]->low;
    for (auto* u : lst) m = std::min(m, u->low);
    return m;
}

bool KLine::has_gap_with_next() const {
    KLine* nx = static_cast<KLine*>(next);
    return !has_overlap(get_klu_min_low(), get_klu_max_high(),
                        nx->get_klu_min_low(), nx->get_klu_max_high(), true);
}

bool KLine::check_fx_valid(KLine* item2, FxCheckMethod method, bool for_virtual) {
    if (fx == FxType::Top) {
        if (for_virtual && item2->dir != KLineDir::Down) return false;
        float item2_high = 0.0f, self_low = 0.0f;
        if (method == FxCheckMethod::Half) {
            item2_high = std::max(item2->pre->high, item2->high);
            self_low = std::min(low, next->low);
        } else if (method == FxCheckMethod::Loss) {
            item2_high = item2->high;
            self_low = low;
        } else {
            if (for_virtual) {
                item2_high = std::max(item2->pre->high, item2->high);
            } else {
                item2_high = std::max(std::max(item2->pre->high, item2->high), item2->next->high);
            }
            self_low = std::min(std::min(pre->low, low), next->low);
        }
        if (method == FxCheckMethod::Totally) return low > item2_high;
        return high > item2_high && item2->low < self_low;
    } else if (fx == FxType::Bottom) {
        if (for_virtual && item2->dir != KLineDir::Up) return false;
        float item2_low = 0.0f, cur_high = 0.0f;
        if (method == FxCheckMethod::Half) {
            item2_low = std::min(item2->pre->low, item2->low);
            cur_high = std::max(high, next->high);
        } else if (method == FxCheckMethod::Loss) {
            item2_low = item2->low;
            cur_high = high;
        } else {
            if (for_virtual) {
                item2_low = std::min(item2->pre->low, item2->low);
            } else {
                item2_low = std::min(std::min(item2->pre->low, item2->low), item2->next->low);
            }
            cur_high = std::max(std::max(pre->high, high), next->high);
        }
        if (method == FxCheckMethod::Totally) return high < item2_low;
        return low < item2_low && item2->high > cur_high;
    }
    throw CChanException("only top/bottom fx can check_valid", ErrCode::BiErr);
}

}  // namespace chan
