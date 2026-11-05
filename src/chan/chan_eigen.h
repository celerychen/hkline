#pragma once
// ============================================================
// chan_eigen：特征序列元素（对应 CEigen），模板参数为 笔 或 线段
// ============================================================
#include "chan_combiner.h"

namespace chan {

template<typename LineT>
class CEigen : public KLineCombiner<LineT> {
public:
    bool gap = false;

    CEigen(LineT* line, KLineDir d) : KLineCombiner<LineT>(line, d) {}

    void update_fx_ele(CEigen<LineT>* p, CEigen<LineT>* n, bool exclude_included = false, int allow_top_equal = 0) {
        KLineCombiner<LineT>::update_fx(p, n, exclude_included, allow_top_equal);
        if ((this->fx == FxType::Top && p->high < this->low) ||
            (this->fx == FxType::Bottom && p->low > this->high))
            gap = true;
    }

    int get_peak_bi_idx() const {
        BiDir bi_dir = this->lst[0]->dir;
        if (bi_dir == BiDir::Up) return this->get_peak_klu(false)->idx - 1;
        return this->get_peak_klu(true)->idx - 1;
    }
};

}  // namespace chan
