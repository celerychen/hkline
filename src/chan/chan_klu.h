#pragma once
// ============================================================
// chan_klu：单根 K 线单元（对应 CKLine_Unit）
// 只保留缠论所需字段；MACD 柱值由外部（indicator::CalcMACD）注入。
// ============================================================
#include "chan_common.h"

namespace chan {

class KLine;  // 前向声明

class KLineUnit {
public:
    CTime time;
    float open = 0.0f, high = 0.0f, low = 0.0f, close = 0.0f;
    float macd = 0.0f;                       // MACD 柱值（背驰用）

    std::vector<KLineUnit*> sub_kl_list;     // 次级别 K 线
    KLineUnit* sup_kl = nullptr;             // 父级别 K 线
    KLine* klc = nullptr;                    // 所属合并 K 线

    int idx = -1;
    int limit_flag = 0;
    KLType kl_type = KLType::KDay;                      // 0 普通 / 1 涨停 / -1 跌停
    KLineUnit* pre = nullptr;
    KLineUnit* next = nullptr;

    KLineUnit(const CTime& t, float o, float h, float l, float c, bool autofix = false)
        : time(t), open(o), high(h), low(l), close(c) {
        check(autofix);
    }

    // 校验 high/low 是否为四价极值；autofix=true 时自动修正
    void check(bool autofix) {
        float lo = std::min(std::min(low, open), std::min(high, close));
        float hi = std::max(std::max(low, open), std::max(high, close));
        if (low > lo) {
            if (autofix) low = lo;
            else throw CChanException(time.to_str() + " low 非最小", ErrCode::KlDataInvalid);
        }
        if (high < hi) {
            if (autofix) high = hi;
            else throw CChanException(time.to_str() + " high 非最大", ErrCode::KlDataInvalid);
        }
    }

    void add_children(KLineUnit* child) { sub_kl_list.push_back(child); }
    void set_parent(KLineUnit* p) { sup_kl = p; }
    void set_klc(KLine* k) { klc = k; }
    void set_idx(int i) { idx = i; }

    void set_pre_klu(KLineUnit* pre_klu) {
        if (pre_klu == nullptr) return;
        pre_klu->next = this;
        this->pre = pre_klu;
    }

    float _low() const { return low; }
    float _high() const { return high; }
};

}  // namespace chan
