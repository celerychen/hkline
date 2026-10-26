// P0 框架：函数注册表 + 名字查找
#include "Formula.h"
#include <cstring>

namespace formula {

static const FnEntry kRegistry[] = {
    // ---------------- ① 均线/平滑 ----------------
    {"MA",    ma::MA,    2, 2},
    {"EMA",   ma::EMA,   2, 2},
    {"SMA",   ma::SMA,   3, 3},
    {"DMA",   ma::DMA,   2, 2},
    {"WMA",   ma::WMA,   2, 2},
    {"EXPMA", ma::EXPMA, 2, 2},
    {"MEMA",  ma::MEMA,  2, 2},
    {"TMA",   ma::TMA,   3, 3},
    // ---------------- ② 引用/时序 ----------------
    {"REF",            ref::REF,            2, 2},
    {"REFX",           ref::REFX,           2, 2},
    {"REFV",           ref::REFV,           2, 2},
    {"BARSCOUNT",      ref::BARSCOUNT,      1, 1},
    {"BARSLAST",       ref::BARSLAST,       1, 1},
    {"BARSLASTCOUNT",  ref::BARSLASTCOUNT,  1, 1},
    {"BARSSINCE",      ref::BARSSINCE,      1, 1},
    {"BARSSINCEN",     ref::BARSSINCEN,     2, 2},
    {"BARSNEXT",       ref::BARSNEXT,       1, 1},
    {"BACKSET",        ref::BACKSET,        2, 2},
    {"VALUEWHEN",      ref::VALUEWHEN,      2, 2},
    {"CURRBARSCOUNT",  ref::CURRBARSCOUNT,  0, 0},
    {"TOTALBARSCOUNT", ref::TOTALBARSCOUNT, 0, 0},
    {"ISLASTBAR",      ref::ISLASTBAR,      0, 0},
    {"TIME",           ref::TIME,           0, 0},
    {"DATE",           ref::DATE,           0, 0},
    {"YEAR",           ref::YEAR,           0, 0},
    {"MONTH",          ref::MONTH,          0, 0},
    {"DAY",            ref::DAY,            0, 0},
    {"HOUR",           ref::HOUR,           0, 0},
    {"MINUTE",         ref::MINUTE,         0, 0},
    {"WEEKDAY",        ref::WEEKDAY,        0, 0},
    // ---------------- ③ 极值/统计 ----------------
    {"HHV",      stats::HHV,      2, 2},
    {"LLV",      stats::LLV,      2, 2},
    {"HHVBARS",  stats::HHVBARS,  2, 2},
    {"LLVBARS",  stats::LLVBARS,  2, 2},
    {"HOD",      stats::HOD,      2, 2},
    {"LOD",      stats::LOD,      2, 2},
    {"CONST",    stats::CONSTLAST, 1, 1},
    {"AVEDEV",   stats::AVEDEV,   2, 2},
    {"BETA",     stats::BETA,     2, 2},
    {"DEVSQ",    stats::DEVSQ,    2, 2},
    {"STD",      stats::STD,      2, 2},
    {"STDP",     stats::STDP,     2, 2},
    {"VAR",      stats::VAR,      2, 2},
    {"VARP",     stats::VARP,     2, 2},
    {"COVAR",    stats::COVAR,    3, 3},
    {"SLOPE",    stats::SLOPE,    2, 2},
    {"FORCAST",  stats::FORCAST,  2, 2},
    // ---------------- ④ 逻辑/条件 ----------------
    {"AND",        logic::AND_,        2, 2},
    {"OR",         logic::OR_,         2, 2},
    {"NOT",        logic::NOT_,        1, 1},
    {"IF",         logic::IF_,         3, 3},
    {"IFC",        logic::IFC,         3, 3},
    {"CROSS",      logic::CROSS,       2, 2},
    {"LONGCROSS",  logic::LONGCROSS,   3, 3},
    {"BETWEEN",    logic::BETWEEN,     3, 3},
    {"COUNT",      logic::COUNT,       2, 2},
    {"SUM",        logic::SUM,         2, 2},
    {"EVERY",      logic::EVERY,       2, 2},
    {"EXIST",      logic::EXIST,       2, 2},
    {"FILTER",     logic::FILTER,      2, 2},
    {"RANGE",      logic::RANGE,       3, 3},
    {"UPNDAY",     logic::UPNDAY,      2, 2},
    {"DOWNNDAY",   logic::DOWNNDAY,    2, 2},
    {"NDAY",       logic::NDAY,        3, 3},
    {"DRAWNULL",   logic::DRAWNULL,    0, 0},
    {"MAX",        logic::MAX_,        2, 2},
    {"MIN",        logic::MIN_,        2, 2},
    // ---------------- ⑤ 数学 ----------------
    {"ABS",      math::ABS,      1, 1},
    {"ACOS",     math::ACOS,     1, 1},
    {"ASIN",     math::ASIN,     1, 1},
    {"ATAN",     math::ATAN,     1, 1},
    {"COS",      math::COS,      1, 1},
    {"SIN",      math::SIN,      1, 1},
    {"TAN",      math::TAN,      1, 1},
    {"EXP",      math::EXP,      1, 1},
    {"LOG",      math::LOG,      1, 1},
    {"SQRT",     math::SQRT,     1, 1},
    {"POW",      math::POW,      2, 2},
    {"MOD",      math::MOD,      2, 2},
    {"INTPART",  math::INTPART,  1, 1},
    {"CEILING",  math::CEILING,  1, 1},
    {"FLOOR",    math::FLOOR,    1, 1},
    {"SIGN",     math::SIGN,     1, 1},
    {"ROUND",    math::ROUND,    1, 1},
    {"REVERSE",  math::REVERSE,  1, 1},
    {"SGN",      math::SGN,      1, 1},
    // ---------------- ⑥ P2 指标（32 个子线；参数可选，缺省用 TD 默认值） ----------------
    {"MACD_DIF",  ind::fn::MACD_DIF,  0, 3},   // MACD_DIF(FAST,SLOW,SIGNAL)
    {"MACD_DEA",  ind::fn::MACD_DEA,  0, 3},
    {"MACD_BAR",  ind::fn::MACD_BAR,  0, 3},
    {"KDJ_K",     ind::fn::KDJ_K,     0, 3},   // KDJ_K(N,M1,M2)
    {"KDJ_D",     ind::fn::KDJ_D,     0, 3},
    {"KDJ_J",     ind::fn::KDJ_J,     0, 3},
    {"BOLL_UP",   ind::fn::BOLL_UP,   0, 2},   // BOLL_UP(N,P)
    {"BOLL_MID",  ind::fn::BOLL_MID,  0, 2},
    {"BOLL_DN",   ind::fn::BOLL_DN,   0, 2},
    {"DMI_PDI",   ind::fn::DMI_PDI,   0, 2},   // DMI_PDI(N,M)
    {"DMI_MDI",   ind::fn::DMI_MDI,   0, 2},
    {"DMI_ADX",   ind::fn::DMI_ADX,   0, 2},
    {"DMI_ADXR",  ind::fn::DMI_ADXR,  0, 2},
    {"RSI",       ind::fn::RSI,       0, 1},   // RSI(N)
    {"BIAS",      ind::fn::BIAS,      0, 1},
    {"OBV",       ind::fn::OBV,       0, 0},
    {"CCI",       ind::fn::CCI,       0, 1},
    {"ATR",       ind::fn::ATR,       0, 1},
    {"WR",        ind::fn::WR,        0, 1},
    {"CR",        ind::fn::CR,        0, 1},
    {"WVAD",      ind::fn::WVAD,      0, 1},
    {"EMV",       ind::fn::EMV,       0, 1},
    {"TRIX",      ind::fn::TRIX_TRIX, 0, 2},   // TRIX(N,M)
    {"TRIX_MA",   ind::fn::TRIX_MA,   0, 2},
    {"ROC",       ind::fn::ROC,       0, 2},   // ROC(N,M)
    {"ROC_MA",    ind::fn::ROC_MA,    0, 2},
    {"MTM",       ind::fn::MTM,       0, 2},   // MTM(N,M)
    {"MTM_MA",    ind::fn::MTM_MA,    0, 2},
    {"PSY",       ind::fn::PSY,       0, 2},   // PSY(N,M)
    {"PSY_MA",    ind::fn::PSY_MA,    0, 2},
    {"BR",        ind::fn::BR,        0, 1},   // BR(N)
    {"AR",        ind::fn::AR,        0, 1},   // AR(N)
};

static const int kRegistryCount = (int)(sizeof(kRegistry) / sizeof(kRegistry[0]));

const FnEntry* Lookup(const char* name) {
    if (name == nullptr) return nullptr;
    for (int i = 0; i < kRegistryCount; ++i)
        if (std::strcmp(kRegistry[i].name, name) == 0) return &kRegistry[i];
    return nullptr;
}

int RegistrySize() { return kRegistryCount; }

const FnEntry* RegistryAt(int i) {
    if (i < 0 || i >= kRegistryCount) return nullptr;
    return &kRegistry[i];
}

} // namespace formula
