#pragma once
// ============================================================
// chan_bsp：买卖点（对应 CBS_Point<LINE_TYPE>）
// ============================================================
#include <map>
#include <string>
#include <vector>

#include "chan_common.h"
#include "chan_klu.h"

namespace chan {

inline std::string bsp_type_str(BspType t) {
    switch (t) {
        case BspType::T1: return "1";
        case BspType::T1P: return "1p";
        case BspType::T2: return "2";
        case BspType::T2S: return "2s";
        case BspType::T3A: return "3a";
        case BspType::T3B: return "3b";
    }
    return "";
}

template<typename LineT>
class CBS_Point {
public:
    LineT* bi = nullptr;
    KLineUnit* klu = nullptr;
    bool is_buy = false;
    std::vector<BspType> type;
    CBS_Point<LineT>* relate_bsp1 = nullptr;
    std::map<std::string, float> features;
    bool is_segbsp = false;

    CBS_Point(LineT* b, bool buy, BspType bs_type, CBS_Point<LineT>* relate,
              const std::map<std::string, float>* feat = nullptr)
        : bi(b), is_buy(buy), relate_bsp1(relate) {
        klu = b->get_end_klu();
        type.push_back(bs_type);
        bi->bsp = this;
        if (feat) features = *feat;
        features["bsp_bi_amp"] = b->amp();
    }

    void add_type(BspType t) { type.push_back(t); }

    std::string type2str() const {
        std::string s;
        for (BspType t : type) {
            if (!s.empty()) s += ",";
            s += bsp_type_str(t);
        }
        return s;
    }

    void add_another_bsp_prop(BspType t, CBS_Point<LineT>* relate) {
        add_type(t);
        if (relate_bsp1 == nullptr) relate_bsp1 = relate;
    }
};

}  // namespace chan
