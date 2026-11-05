#pragma once
// ============================================================
// chan_combiner：合并器模板基类（对应 CKLine_Combiner<T>）
// 同时服务 K线 / 特征序列（笔）的包含合并与分形识别。
// 约定：T 必须提供 _high() / _low()
// ============================================================
#include "chan_common.h"
#include "chan_klu.h"

namespace chan {

template<typename T>
class KLineCombiner {
public:
    float high = 0.0f, low = 0.0f;
    std::vector<T*> lst;
    KLineDir dir;
    FxType fx = FxType::Unknown;
    KLineCombiner<T>* pre = nullptr;
    KLineCombiner<T>* next = nullptr;

    KLineCombiner(T* unit, KLineDir d) : dir(d) {
        high = unit->_high();
        low = unit->_low();
        lst.push_back(unit);
    }
    virtual ~KLineCombiner() = default;

    // 对应 test_combine：返回两元素关系
    KLineDir test_combine(T* unit, bool exclude_included = false, int allow_top_equal = 0) const {
        float uh = unit->_high();
        float ul = unit->_low();
        if (high >= uh && low <= ul) return KLineDir::Combine;
        if (high <= uh && low >= ul) {
            if (allow_top_equal == 1 && high == uh && low > ul) return KLineDir::Down;
            if (allow_top_equal == -1 && low == ul && high < uh) return KLineDir::Up;
            return exclude_included ? KLineDir::Included : KLineDir::Combine;
        }
        if (high > uh && low > ul) return KLineDir::Down;
        if (high < uh && low < ul) return KLineDir::Up;
        throw CChanException("combine type unknown", ErrCode::CombinerErr);
    }

    // 对应 try_add：合并则吸收并更新 high/low，返回方向
    KLineDir try_add(T* unit, bool exclude_included = false, int allow_top_equal = 0,
                     bool skip_update_input = false) {
        KLineDir d = test_combine(unit, exclude_included, allow_top_equal);
        if (d == KLineDir::Combine) {
            lst.push_back(unit);
            if (!skip_update_input) on_combine(unit);
            float uh = unit->_high();
            float ul = unit->_low();
            if (dir == KLineDir::Up) {
                if (uh != ul || uh != high) { high = std::max(high, uh); low = std::max(low, ul); }
            } else if (dir == KLineDir::Down) {
                if (uh != ul || ul != low) { high = std::min(high, uh); low = std::min(low, ul); }
            } else {
                throw CChanException("combine dir err", ErrCode::CombinerErr);
            }
        }
        return d;
    }

    // 对应 update_fx：用前后邻居判断顶底分形
    void update_fx(KLineCombiner<T>* p, KLineCombiner<T>* n, bool exclude_included = false,
                   int allow_top_equal = 0) {
        set_next(n);
        set_pre(p);
        n->set_pre(this);
        if (exclude_included) {
            if (p->high < high && n->high <= high && n->low < low) {
                if (allow_top_equal == 1 || n->high < high) fx = FxType::Top;
            } else if (n->high > high && p->low > low && n->low >= low) {
                if (allow_top_equal == -1 || n->low > low) fx = FxType::Bottom;
            }
        } else if (p->high < high && n->high < high && p->low < low && n->low < low) {
            fx = FxType::Top;
        } else if (p->high > high && n->high > high && p->low > low && n->low > low) {
            fx = FxType::Bottom;
        }
    }

    T* get_high_peak_klu() const {
        for (auto it = lst.rbegin(); it != lst.rend(); ++it)
            if ((*it)->_high() == high) return *it;
        throw CChanException("can't find high peak", ErrCode::CombinerErr);
    }
    T* get_low_peak_klu() const {
        for (auto it = lst.rbegin(); it != lst.rend(); ++it)
            if ((*it)->_low() == low) return *it;
        throw CChanException("can't find low peak", ErrCode::CombinerErr);
    }
    T* get_peak_klu(bool is_high) const { return is_high ? get_high_peak_klu() : get_low_peak_klu(); }

    void set_pre(KLineCombiner<T>* p) { pre = p; }
    void set_next(KLineCombiner<T>* n) { next = n; }
    void set_fx(FxType f) { fx = f; }
    KLineCombiner<T>* get_next() const { return next; }

protected:
    virtual void on_combine(T* unit) { (void)unit; }
};

}  // namespace chan
