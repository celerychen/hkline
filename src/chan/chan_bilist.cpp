#include "chan_bilist.h"

namespace chan {

bool CBiList::try_create_first_bi(KLine* klc) {
    for (KLine* free_klc : free_klc_lst) {
        if (free_klc->fx == klc->fx) continue;
        if (can_make_bi(klc, free_klc)) {
            add_new_bi(free_klc, klc);
            last_end = klc;
            return true;
        }
    }
    free_klc_lst.push_back(klc);
    last_end = klc;
    return false;
}

bool CBiList::update_bi(KLine* klc, KLine* last_klc, bool cal_virtual) {
    bool flag1 = update_bi_sure(klc);
    if (cal_virtual) {
        bool flag2 = try_add_virtual_bi(last_klc);
        return flag1 || flag2;
    }
    return flag1;
}

bool CBiList::can_update_peak(KLine* klc) {
    if (config.bi_allow_sub_peak || bi_list.size() < 2) return false;
    if (bi_list.back()->is_down() && klc->high < bi_list.back()->get_begin_val()) return false;
    if (bi_list.back()->is_up() && klc->low > bi_list.back()->get_begin_val()) return false;
    if (!end_is_peak(bi_list[bi_list.size() - 2]->begin_klc, klc)) return false;
    if (bi_list.back()->is_down() && bi_list.back()->get_end_val() < bi_list[bi_list.size() - 2]->get_begin_val()) return false;
    if (bi_list.back()->is_up() && bi_list.back()->get_end_val() > bi_list[bi_list.size() - 2]->get_begin_val()) return false;
    return true;
}

bool CBiList::update_peak(KLine* klc, bool for_virtual) {
    if (!can_update_peak(klc)) return false;
    CBi* tmp_last_bi = bi_list.back();
    bi_list.pop_back();
    if (!try_update_end(klc, for_virtual)) {
        bi_list.push_back(tmp_last_bi);
        return false;
    }
    if (for_virtual) bi_list.back()->append_sure_end(tmp_last_bi->end_klc);
    return true;
}

bool CBiList::update_bi_sure(KLine* klc) {
    int tmp_end = get_last_klu_of_last_bi();
    delete_virtual_bi();
    if (klc->fx == FxType::Unknown) return tmp_end != get_last_klu_of_last_bi();
    if (last_end == nullptr || bi_list.empty()) return try_create_first_bi(klc);
    if (klc->fx == last_end->fx) return try_update_end(klc);
    if (can_make_bi(klc, last_end)) {
        add_new_bi(last_end, klc);
        last_end = klc;
        return true;
    }
    if (update_peak(klc)) return true;
    return tmp_end != get_last_klu_of_last_bi();
}

void CBiList::delete_virtual_bi() {
    if (!bi_list.empty() && !bi_list.back()->is_sure) {
        std::vector<KLine*> sure_end_list = bi_list.back()->sure_end;
        if (!sure_end_list.empty()) {
            bi_list.back()->restore_from_virtual_end(sure_end_list[0]);
            last_end = bi_list.back()->end_klc;
            for (size_t i = 1; i < sure_end_list.size(); ++i) {
                add_new_bi(last_end, sure_end_list[i], true);
                last_end = bi_list.back()->end_klc;
            }
        } else {
            bi_list.pop_back();
        }
    }
    last_end = bi_list.empty() ? nullptr : bi_list.back()->end_klc;
    if (!bi_list.empty()) bi_list.back()->next = nullptr;
}

bool CBiList::try_add_virtual_bi(KLine* klc, bool need_del_end) {
    if (need_del_end) delete_virtual_bi();
    if (bi_list.empty()) return false;
    if (klc->idx == bi_list.back()->end_klc->idx) return false;
    if ((bi_list.back()->is_up() && klc->high >= bi_list.back()->end_klc->high) ||
        (bi_list.back()->is_down() && klc->low <= bi_list.back()->end_klc->low)) {
        bi_list.back()->update_virtual_end(klc);
        return true;
    }
    KLine* tmp_klc = klc;
    while (tmp_klc && tmp_klc->idx > bi_list.back()->end_klc->idx) {
        if (can_make_bi(tmp_klc, bi_list.back()->end_klc, true)) {
            add_new_bi(last_end, tmp_klc, false);
            return true;
        } else if (update_peak(tmp_klc, true)) {
            return true;
        }
        tmp_klc = tmp_klc->get_pre();
    }
    return false;
}

void CBiList::add_new_bi(KLine* pre_klc, KLine* cur_klc, bool is_sure) {
    bi_list.push_back(new CBi(pre_klc, cur_klc, (int)bi_list.size(), is_sure));
    if (bi_list.size() >= 2) {
        bi_list[bi_list.size() - 2]->next = bi_list.back();
        bi_list.back()->pre = bi_list[bi_list.size() - 2];
    }
}

bool CBiList::satisfy_bi_span(KLine* klc, KLine* last_end) {
    int bi_span = get_klc_span(klc, last_end);
    if (config.is_strict) return bi_span >= 4;
    int uint_kl_cnt = 0;
    KLine* tmp_klc = last_end->get_next_klc();
    while (tmp_klc) {
        uint_kl_cnt += (int)tmp_klc->lst.size();
        if (!tmp_klc->get_next_klc()) return false;
        if (tmp_klc->get_next_klc()->idx < klc->idx) tmp_klc = tmp_klc->get_next_klc();
        else break;
    }
    return bi_span >= 3 && uint_kl_cnt >= 3;
}

int CBiList::get_klc_span(KLine* klc, KLine* last_end) {
    int span = klc->idx - last_end->idx;
    if (!config.gap_as_kl) return span;
    if (span >= 4) return span;
    KLine* tmp_klc = last_end;
    while (tmp_klc && tmp_klc->idx < klc->idx) {
        if (tmp_klc->has_gap_with_next()) span += 1;
        tmp_klc = tmp_klc->get_next_klc();
    }
    return span;
}

bool CBiList::can_make_bi(KLine* klc, KLine* last_end, bool for_virtual) {
    bool satisfy_span = (config.bi_algo == "fx") ? true : satisfy_bi_span(klc, last_end);
    if (!satisfy_span) return false;
    if (!last_end->check_fx_valid(klc, config.bi_fx_check, for_virtual)) return false;
    if (config.bi_end_is_peak && !end_is_peak(last_end, klc)) return false;
    return true;
}

bool CBiList::try_update_end(KLine* klc, bool for_virtual) {
    auto check_top = [&](KLine* k) -> bool {
        return for_virtual ? (k->dir == KLineDir::Up) : (k->fx == FxType::Top);
    };
    auto check_bottom = [&](KLine* k) -> bool {
        return for_virtual ? (k->dir == KLineDir::Down) : (k->fx == FxType::Bottom);
    };
    if (bi_list.empty()) return false;
    CBi* last_bi = bi_list.back();
    if ((last_bi->is_up() && check_top(klc) && klc->high >= last_bi->get_end_val()) ||
        (last_bi->is_down() && check_bottom(klc) && klc->low <= last_bi->get_end_val())) {
        if (for_virtual) last_bi->update_virtual_end(klc);
        else last_bi->update_new_end(klc);
        last_end = klc;
        return true;
    }
    return false;
}

int CBiList::get_last_klu_of_last_bi() const {
    return bi_list.empty() ? -1 : bi_list.back()->get_end_klu()->idx;
}

bool end_is_peak(KLine* last_end, KLine* cur_end) {
    if (last_end->fx == FxType::Bottom) {
        float cmp_thred = cur_end->high;
        KLine* klc = last_end->get_next_klc();
        while (true) {
            if (klc->idx >= cur_end->idx) return true;
            if (klc->high > cmp_thred) return false;
            klc = klc->get_next_klc();
        }
    } else if (last_end->fx == FxType::Top) {
        float cmp_thred = cur_end->low;
        KLine* klc = last_end->get_next_klc();
        while (true) {
            if (klc->idx >= cur_end->idx) return true;
            if (klc->low < cmp_thred) return false;
            klc = klc->get_next_klc();
        }
    }
    return true;
}

}  // namespace chan
