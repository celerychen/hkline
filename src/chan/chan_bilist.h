#pragma once
// ============================================================
// chan_bilist：笔列表与笔生成算法（对应 CBiList）
// ============================================================
#include <vector>

#include "chan_bi.h"
#include "chan_config.h"
#include "chan_klc.h"

namespace chan {

class CBiList {
public:
    std::vector<CBi*> bi_list;
    KLine* last_end = nullptr;              // 最后一笔的尾部
    BiConfig config;
    std::vector<KLine*> free_klc_lst;       // 首笔未画出前的缓存

    CBiList() {}
    explicit CBiList(const BiConfig& c) : config(c) {}

    size_t size() const { return bi_list.size(); }
    CBi* operator[](size_t i) const { return bi_list[i]; }
    CBi* back() const { return bi_list.back(); }
    bool empty() const { return bi_list.empty(); }

    bool try_create_first_bi(KLine* klc);
    bool update_bi(KLine* klc, KLine* last_klc, bool cal_virtual);
    bool can_update_peak(KLine* klc);
    bool update_peak(KLine* klc, bool for_virtual = false);
    bool update_bi_sure(KLine* klc);
    void delete_virtual_bi();
    bool try_add_virtual_bi(KLine* klc, bool need_del_end = false);
    void add_new_bi(KLine* pre_klc, KLine* cur_klc, bool is_sure = true);
    bool satisfy_bi_span(KLine* klc, KLine* last_end);
    int get_klc_span(KLine* klc, KLine* last_end);
    bool can_make_bi(KLine* klc, KLine* last_end, bool for_virtual = false);
    bool try_update_end(KLine* klc, bool for_virtual = false);
    int get_last_klu_of_last_bi() const;    // 返回 idx，-1 表示无
};

// 笔尾是否为极值（对应 end_is_peak）
bool end_is_peak(KLine* last_end, KLine* cur_end);

}  // namespace chan
