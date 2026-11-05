#pragma once
// ============================================================
// chan_klc：合并后的 K 线（对应 CKLine），继承合并器基类
// ============================================================
#include "chan_combiner.h"
#include "chan_common.h"
#include "chan_klu.h"

namespace chan {

class KLine : public KLineCombiner<KLineUnit> {
public:
    int idx = 0;
    KLType kl_type = KLType::KDay;

    KLine(KLineUnit* unit, int i, KLineDir d = KLineDir::Up)
        : KLineCombiner<KLineUnit>(unit, d), idx(i) {
        unit->set_klc(this);
    }

    KLine* get_pre() const { return static_cast<KLine*>(pre); }
    KLine* get_next_klc() const { return static_cast<KLine*>(next); }
    void set_pre_klc(KLine* p) { set_pre(p); }
    void set_next_klc(KLine* n) { set_next(n); }

    float get_klu_max_high() const;
    float get_klu_min_low() const;

    // 与后一根合并K线是否有缺口（无重叠）
    bool has_gap_with_next() const;

    // 分形校验（对应 check_fx_valid）
    bool check_fx_valid(KLine* item2, FxCheckMethod method, bool for_virtual = false);

protected:
    void on_combine(KLineUnit* unit) override { unit->set_klc(this); }
};

}  // namespace chan
