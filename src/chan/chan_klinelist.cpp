#include "chan_klinelist.h"
#include <cstdio>

namespace chan {

void KLineList::add_single_klu(KLineUnit* klu) {
    if (lst.empty()) {
        lst.push_back(new KLine(klu, 0));
        return;
    }
    KLineDir d = lst.back()->try_add(klu);
    if (d != KLineDir::Combine) {
        lst.push_back(new KLine(klu, (int)lst.size(), d));
        if (lst.size() >= 3) {
            lst[lst.size() - 2]->update_fx(lst[lst.size() - 3], lst.back());
        }
        if (bi_list.update_bi(lst[lst.size() - 2], lst.back(), step_calculation) && step_calculation) {
            // step 模式下的增量线段/中枢计算（暂不实现）
        }
    } else if (step_calculation && bi_list.try_add_virtual_bi(lst.back(), true)) {
        // step 模式下的增量线段/中枢计算（暂不实现）
    }
}

void KLineList::finish() {
    if (!step_calculation && !lst.empty()) {
        bi_list.try_add_virtual_bi(lst.back());
    }
    last_sure_seg_start_bi_idx = cal_seg(bi_list.bi_list, seg_list, last_sure_seg_start_bi_idx);
    if (zs_list) zs_list->cal_bi_zs(bi_list.bi_list, seg_list);
    if (zs_list && seg_list) update_zs_in_seg(bi_list.bi_list, seg_list, zs_list);

    last_sure_segseg_start_bi_idx = cal_seg(seg_list->lst, segseg_list, last_sure_segseg_start_bi_idx);
    if (segzs_list) segzs_list->cal_bi_zs(seg_list->lst, segseg_list);
    if (segzs_list && segseg_list) update_zs_in_seg(seg_list->lst, segseg_list, segzs_list);

    // 买卖点：先线段买卖点，再笔买卖点（与 cal_seg_and_zs 顺序一致）
    if (seg_bs_point_lst && segseg_list) seg_bs_point_lst->cal(seg_list->lst, segseg_list);
    if (bs_point_lst && seg_list) bs_point_lst->cal(bi_list.bi_list, seg_list);
}

}  // namespace chan
