#pragma once
// ============================================================
// chan_klinelist：K线列表与笔级编排（对应 CKLine_List 的 K线合并 + 笔部分）
// 先实现到"笔"；线段/中枢/买卖点在后续文件补充。
// ============================================================
#include <vector>

#include "chan_bilist.h"
#include "chan_bsplist.h"
#include "chan_config.h"
#include "chan_klc.h"
#include "chan_seglist.h"
#include "chan_seglistchan.h"
#include "chan_zslist.h"

namespace chan {

class KLineList {
public:
    KLType kl_type = KLType::KDay;
    const ChanConfig* config = nullptr;
    std::vector<KLine*> lst;        // 合并K线
    CBiList bi_list;
    CSegListChan<CBi>* seg_list = nullptr;
    CSegListChan<CSeg<CBi>>* segseg_list = nullptr;
    CZSList<CBi>* zs_list = nullptr;
    CZSList<CSeg<CBi>>* segzs_list = nullptr;
    CBSPointList<CBi>* bs_point_lst = nullptr;
    CBSPointList<CSeg<CBi>>* seg_bs_point_lst = nullptr;
    int last_sure_seg_start_bi_idx = -1;
    int last_sure_segseg_start_bi_idx = -1;
    bool step_calculation = false;

    KLineList(KLType t, const ChanConfig& c) : kl_type(t), config(&c), bi_list(c.bi) {
        seg_list = new CSegListChan<CBi>(c.seg, SegType::Bi);
        segseg_list = new CSegListChan<CSeg<CBi>>(c.seg, SegType::Seg);
        zs_list = new CZSList<CBi>(c.zs);
        segzs_list = new CZSList<CSeg<CBi>>(c.zs);
        bs_point_lst = new CBSPointList<CBi>(c.bs_point);
        seg_bs_point_lst = new CBSPointList<CSeg<CBi>>(c.seg_bs_point);
    }

    void add_single_klu(KLineUnit* klu);
    void finish();                  // 对应 cal_seg_and_zs 的收尾（补虚笔）

    size_t size() const { return lst.size(); }
    KLine* operator[](size_t i) const { return lst[i]; }
    KLine* back() const { return lst.empty() ? nullptr : lst.back(); }
};

}  // namespace chan
