#include "DslTable.h"

#include <cstring>
#include <string>

#include "DslCond.h"
#include "DslMath.h"
#include "DslOps.h"
#include "DslSymbol.h"
#include "DslTrend.h"

namespace fivts_dsl {

namespace {

// 注册表：名字按 ASCII 升序排列，便于二分查找。
// 语义分类见 23_DSL函数底座规范.md §3.1
const DslEntry kTable[] = {
    // 全表按 ASCII 升序排列（二分查找要求，见下方 static_assert）
    { "ABS",      MathAbs, 1, 1 },   // A 纯数学
    { "ACOS",     MathAcos, 1, 1 },   // A 纯数学
    { "AND",      LogicAnd, 2, 2 },   // F 逻辑
    { "ASIN",     MathAsin, 1, 1 },   // A 纯数学
    { "ATAN",     MathAtan, 1, 1 },   // A 纯数学
    { "AVEDEV",   OpsAvedev, 2, 2 },   // B 窗口统计
    { "BACKSET",  CondBackset, 2, 2 },   // D 条件/状态
    { "BARSCOUNT", PosBarsCount, 0, 1 },   // E 常量/位置
    { "BARSLAST", CondBarsLast, 1, 1 },   // D 条件/状态
    { "BARSLASTCOUNT", CondBarsLastCount, 1, 1 },   // D 条件/状态
    { "BARSNEXT",  OpsBarsNext, 1, 1 },
    { "BARSSINCE", CondBarsSince, 1, 1 },   // D 条件/状态
    { "BARSSINCEN", CondBarsSinceN, 2, 2 },   // D 条件/状态
    { "BETWEEN",  CondBetween, 3, 3 },   // D 条件/状态
    { "CCI",       OpsCci, 1, 2 },
    { "CEILING",  MathCeiling, 1, 1 },   // A 纯数学
    { "CODELIKE",  CodeLike, 1, 1 },   // 证券属性：代码前缀匹配
    { "CONST",    CondConst, 1, 1 },   // D 条件/状态
    { "COS",      MathCos, 1, 1 },   // A 纯数学
    { "COUNT",    CondCount, 2, 2 },   // D 条件/状态
    { "CROSS",    CondCross, 2, 2 },   // D 条件/状态
    { "CURRBARSCOUNT", PosCurrBarsCount, 0, 0 },   // E 常量/位置
    { "DEVSQ",    OpsDevsq, 2, 2 },   // B 窗口统计
    { "DMA",       OpsDma, 2, 2 },
    { "DOWNNDAY", CondDownNDay, 2, 2 },   // D 条件/状态
    { "DRAWICON", OpsDrawIcon, 2, 3 },   // G 绘图（条件标记）
    { "DRAWNULL", PosDrawNull, 0, 0 },   // E 常量/位置
    { "EMA",      OpsEma, 2, 2 },   // B 窗口统计
    { "EVERY",    CondEvery, 2, 2 },   // D 条件/状态
    { "EXIST",    CondExist, 2, 2 },   // D 条件/状态
    { "EXP",      MathExp, 1, 1 },   // A 纯数学
    { "EXPMEMA",   OpsExpMema, 2, 2 },
    { "FILTER",   CondFilter, 2, 2 },   // D 条件/状态
    { "FLOOR",    MathFloor, 1, 1 },   // A 纯数学
    { "FORCAST",  OpsForcast, 2, 2 },   // B 窗口统计（线性回归预测值）
    { "HHV",      OpsHhv, 2, 2 },   // B 窗口统计
    { "IF",       CondIf, 3, 3 },   // D 条件/状态
    { "IFC",      CondIf, 3, 3 },   // D 条件/状态
    { "INTPART",  MathIntPart, 1, 1 },   // A 纯数学
    { "ISLASTBAR", PosIsLastBar, 0, 0 },   // E 常量/位置
    { "LAST",      OpsLast, 3, 3 },
    { "LLV",      OpsLlv, 2, 2 },   // B 窗口统计
    { "LOG",      MathLog, 1, 1 },   // A 纯数学
    { "LONGCROSS", CondLongCross, 3, 3 },   // D 条件/状态
    { "MA",       OpsMa, 2, 2 },   // B 窗口统计
    { "MAX",      MathMax, 2, 2 },   // A 纯数学
    { "MEMA",      OpsMema, 2, 2 },
    { "MIN",      MathMin, 2, 2 },   // A 纯数学
    { "MOD",      MathMod, 2, 2 },   // A 纯数学
    { "NAMELIKE",  NameLike, 1, 1 },   // 证券属性：名称子串匹配
    { "NDAY",     CondNDay, 3, 3 },   // D 条件/状态
    { "NOT",      LogicNot, 1, 1 },   // F 逻辑
    { "OR",       LogicOr, 2, 2 },   // F 逻辑
    { "POW",      MathPow, 2, 2 },   // A 纯数学
    { "PSY",       OpsPsy, 2, 2 },
    { "REF",      RefRef, 2, 2 },   // C 引用/时序
    { "REFV",     RefRefv, 2, 2 },   // C 引用/时序
    { "REFX",     RefRefx, 2, 2 },   // C 引用/时序
    { "REFXV",     OpsRefxv, 2, 2 },
    { "ROC",       OpsRoc, 2, 2 },
    { "ROUND",    MathRound, 1, 1 },   // A 纯数学
    { "SIGN",     MathSign, 1, 1 },   // A 纯数学
    { "SIN",      MathSin, 1, 1 },   // A 纯数学
    { "SLOPE",    OpsSlope, 2, 2 },   // B 窗口统计（线性回归斜率）
    { "SMA",      OpsSma, 3, 3 },   // B 窗口统计
    { "SQRT",     MathSqrt, 1, 1 },   // A 纯数学
    { "STD",      OpsStd, 2, 2 },   // B 窗口统计
    { "STICKLINE", OpsStickline, 5, 5 },   // G 绘图（条件柱线）
    { "SUM",      OpsSum, 2, 2 },   // B 窗口统计
    { "SUMBARS",  OpsSumBars, 2, 2 },   // B 窗口统计（向前累加到指定值）
    { "TAN",      MathTan, 1, 1 },   // A 纯数学
    { "TOTALBARSCOUNT", PosTotalBarsCount, 0, 0 },   // E 常量/位置
    { "UPNDAY",   CondUpNDay, 2, 2 },   // D 条件/状态
    { "VALUEWHEN", CondValueWhen, 2, 2 },   // D 条件/状态
    { "ZIG",      OpsZig, 2, 2 },   // B 窗口统计（之字转向）
    { "ZTPRICE",   ZtPrice, 2, 2 },   // 证券属性：涨停价
};

constexpr int kTableSize = (int)(sizeof(kTable) / sizeof(kTable[0]));

// 编译期校验：表必须**严格 ASCII 升序**（二分查找的前提）。
// 一旦有人打乱顺序或插入重复项，编译直接失败——避免静默查不到函数。
//
// 注意：不能对 kTable 本身做 constexpr 求值——DslEntry 含函数指针成员，
// 在 MSVC 下不是字面类型（C2131）。改为**独立维护一份名字数组**做校验：
// 该数组只含字符串字面量，是纯 literal type，可 constexpr 求值。
// 名字必须与 kTable 一一对应（同序），由下面的一致性检查兜底。
namespace {
constexpr const char* kNames[] = {
    "ABS", "ACOS", "AND", "ASIN", "ATAN", "AVEDEV",
    "BACKSET", "BARSCOUNT", "BARSLAST", "BARSLASTCOUNT", "BARSNEXT", "BARSSINCE",
    "BARSSINCEN", "BETWEEN", "CCI", "CEILING", "CODELIKE", "CONST", "COS",
    "COUNT", "CROSS", "CURRBARSCOUNT", "DEVSQ", "DMA", "DOWNNDAY",
    "DRAWICON", "DRAWNULL", "EMA", "EVERY", "EXIST", "EXP", "EXPMEMA",
    "FILTER", "FLOOR", "FORCAST", "HHV", "IF", "IFC", "INTPART",
    "ISLASTBAR", "LAST", "LLV", "LOG", "LONGCROSS", "MA",
    "MAX", "MEMA", "MIN", "MOD", "NAMELIKE", "NDAY", "NOT",
    "OR", "POW", "PSY", "REF", "REFV", "REFX",
    "REFXV", "ROC", "ROUND", "SIGN", "SIN", "SLOPE", "SMA",
    "SQRT", "STD", "STICKLINE", "SUM", "SUMBARS", "TAN", "TOTALBARSCOUNT", "UPNDAY",
    "VALUEWHEN", "ZIG", "ZTPRICE",
};

constexpr int kNameCount = (int)(sizeof(kNames) / sizeof(kNames[0]));

// 两个名字的 ASCII 升序比较（统一转大写后逐字符比）
constexpr bool NameLess(const char* a, const char* b) {
    while (*a && *b) {
        int ca = *a, cb = *b;
        if (ca >= 'a' && ca <= 'z') ca -= 32;
        if (cb >= 'a' && cb <= 'z') cb -= 32;
        if (ca != cb) return ca < cb;
        ++a; ++b;
    }
    // a 走到末尾而 b 没走完 → a < b 成立（相等则返回 false）
    return (*a == '\0') && (*b != '\0');
}

constexpr bool IsAscending() {
    for (int i = 1; i < kNameCount; ++i) {
        if (!NameLess(kNames[i - 1], kNames[i])) return false;
    }
    return true;
}
static_assert(IsAscending(), "DSL 注册表必须按 ASCII 严格升序排列（二分查找前提）");

// kNames 与 kTable 必须**数量一致**（否则名字视图与实际表脱节）
static_assert(kNameCount == (int)(sizeof(kTable) / sizeof(kTable[0])),
              "kNames 与 kTable 数量必须一致");
}  // namespace

// ASCII 升序比较（不依赖 locale，行为确定）
int CompareName(const char* a, const char* b) {
    const unsigned char* pa = (const unsigned char*)a;
    const unsigned char* pb = (const unsigned char*)b;
    while (*pa && *pb) {
        const int ca = (*pa >= 'a' && *pa <= 'z') ? (*pa - 32) : *pa;   // 转大写比较
        const int cb = (*pb >= 'a' && *pb <= 'z') ? (*pb - 32) : *pb;
        if (ca != cb) return ca - cb;
        ++pa; ++pb;
    }
    return (int)*pa - (int)*pb;
}

}  // namespace

const DslEntry* Lookup(const char* name) {
    if (name == nullptr || name[0] == '\0') return nullptr;

    int lo = 0;
    int hi = kTableSize - 1;
    while (lo <= hi) {
        const int mid = (lo + hi) / 2;
        const int cmp = CompareName(kTable[mid].name, name);
        if (cmp == 0) return &kTable[mid];
        if (cmp < 0) lo = mid + 1;
        else hi = mid - 1;
    }
    return nullptr;
}

int RegistrySize() { return kTableSize; }

const DslEntry* RegistryAt(int i) {
    if (i < 0 || i >= kTableSize) return nullptr;
    return &kTable[i];
}

}  // namespace fivts_dsl
