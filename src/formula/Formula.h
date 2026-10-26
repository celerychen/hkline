#pragma once
// ============================================================
// P0 框架 + P1 核心公式函数（86 个）声明
// 设计要点：
//   1) Series  = vector<float>，与 bars 等长，NaN 表示该位置无有效值
//   2) Arg     = 常量 或 序列（统一参数模型）
//   3) FnImpl  = void(ctx, args, argc, out, n)  —— 所有函数同一签名
//   4) NaN 传播：输入无效 => 输出无效（如 MA(C,5) 前 4 根必须是 NaN）
// ============================================================
#include <vector>
#include <cstdint>
#include "KLineData.h"   // Bar / KLineSeries / NaNf / IsValid

namespace formula {

// ---------------- 序列 ----------------
struct Series {
    std::vector<float> v;
    void   Alloc(int n) { v.assign((size_t)(n > 0 ? n : 0), NaNf()); }
    int    Size() const { return (int)v.size(); }
    float  operator[](int i) const { return v[(size_t)i]; }
    float& operator[](int i)       { return v[(size_t)i]; }
};

// ---------------- 参数（常量 或 序列） ----------------
struct Arg {
    bool          isConst = true;
    float         c       = 0.f;
    const Series* s       = nullptr;

    static Arg C(float v)          { Arg a; a.isConst = true;  a.c = v; return a; }
    static Arg S(const Series* v)  { Arg a; a.isConst = false; a.s = v; return a; }
};

// ---------------- 上下文 ----------------
struct FnCtx {
    const KLineSeries* bars = nullptr;
    int                n    = 0;   // = bars->size()

    float At(const Arg& a, int i) const {
        if (a.isConst) return a.c;
        if (a.s == nullptr || i < 0 || i >= a.s->Size()) return NaNf();
        return a.s->v[(size_t)i];
    }
    float Open(int i)   const { return (*bars)[(size_t)i].open; }
    float High(int i)   const { return (*bars)[(size_t)i].high; }
    float Low(int i)    const { return (*bars)[(size_t)i].low; }
    float Close(int i)  const { return (*bars)[(size_t)i].close; }
    float Volume(int i) const { return (*bars)[(size_t)i].volume; }
};

// ---------------- 函数签名与注册表 ----------------
using FnImpl = void (*)(const FnCtx& ctx, const Arg* args, int argc, float* out, int n);

struct FnEntry {
    const char* name;
    FnImpl      impl;
    int         minArgs;
    int         maxArgs;   // -1 = 可变
};

const FnEntry* Lookup(const char* name);   // 按名字查（大小写敏感）
int            RegistrySize();
const FnEntry* RegistryAt(int i);

// ---------------- 公共工具 ----------------
inline void FillNaN(float* out, int n) {
    for (int i = 0; i < n; ++i) out[i] = NaNf();
}
inline int  IArg(const FnCtx& ctx, const Arg* a, int idx, int defVal) {
    float v = ctx.At(a[idx], 0);
    if (!IsValid(v)) return defVal;
    int iv = (int)v;
    return iv > 0 ? iv : defVal;
}
inline float FArg(const FnCtx& ctx, const Arg* a, int idx, float defVal) {
    float v = ctx.At(a[idx], 0);
    return IsValid(v) ? v : defVal;
}

// ============================================================
// ① 均线/平滑（8）
// ============================================================
namespace ma {
void MA(const FnCtx&, const Arg*, int, float*, int);      // MA(X,N)
void EMA(const FnCtx&, const Arg*, int, float*, int);     // EMA(X,N)
void SMA(const FnCtx&, const Arg*, int, float*, int);     // SMA(X,N,M)
void DMA(const FnCtx&, const Arg*, int, float*, int);     // DMA(X,A)
void WMA(const FnCtx&, const Arg*, int, float*, int);     // WMA(X,N)
void EXPMA(const FnCtx&, const Arg*, int, float*, int);   // EXPMA(X,N)
void MEMA(const FnCtx&, const Arg*, int, float*, int);    // MEMA(X,N)
void TMA(const FnCtx&, const Arg*, int, float*, int);     // TMA(X,A,N)
} // namespace ma

// ============================================================
// ② 引用/时序（22）
// ============================================================
namespace ref {
void REF(const FnCtx&, const Arg*, int, float*, int);            // REF(X,N)
void REFX(const FnCtx&, const Arg*, int, float*, int);           // REFX(X,N) 允许负 N
void REFV(const FnCtx&, const Arg*, int, float*, int);           // REFV(X,N)
void BARSCOUNT(const FnCtx&, const Arg*, int, float*, int);      // BARSCOUNT(X)
void BARSLAST(const FnCtx&, const Arg*, int, float*, int);       // BARSLAST(COND)
void BARSLASTCOUNT(const FnCtx&, const Arg*, int, float*, int);  // BARSLASTCOUNT(COND)
void BARSSINCE(const FnCtx&, const Arg*, int, float*, int);      // BARSSINCE(COND)
void BARSSINCEN(const FnCtx&, const Arg*, int, float*, int);     // BARSSINCEN(COND,N)
void BARSNEXT(const FnCtx&, const Arg*, int, float*, int);       // BARSNEXT(COND) 未来函数
void BACKSET(const FnCtx&, const Arg*, int, float*, int);        // BACKSET(COND,N) 未来函数
void VALUEWHEN(const FnCtx&, const Arg*, int, float*, int);      // VALUEWHEN(COND,X)
void CURRBARSCOUNT(const FnCtx&, const Arg*, int, float*, int);  // 距最后一根
void TOTALBARSCOUNT(const FnCtx&, const Arg*, int, float*, int); // 总周期数
void ISLASTBAR(const FnCtx&, const Arg*, int, float*, int);      // 是否最后一根
void TIME(const FnCtx&, const Arg*, int, float*, int);
void DATE(const FnCtx&, const Arg*, int, float*, int);
void YEAR(const FnCtx&, const Arg*, int, float*, int);
void MONTH(const FnCtx&, const Arg*, int, float*, int);
void DAY(const FnCtx&, const Arg*, int, float*, int);
void HOUR(const FnCtx&, const Arg*, int, float*, int);
void MINUTE(const FnCtx&, const Arg*, int, float*, int);
void WEEKDAY(const FnCtx&, const Arg*, int, float*, int);
} // namespace ref

// ============================================================
// ③ 极值/统计（17）
// ============================================================
namespace stats {
void HHV(const FnCtx&, const Arg*, int, float*, int);        // HHV(X,N)
void LLV(const FnCtx&, const Arg*, int, float*, int);        // LLV(X,N)
void HHVBARS(const FnCtx&, const Arg*, int, float*, int);    // 最高值距今
void LLVBARS(const FnCtx&, const Arg*, int, float*, int);    // 最低值距今
void HOD(const FnCtx&, const Arg*, int, float*, int);        // 同 HHVBARS
void LOD(const FnCtx&, const Arg*, int, float*, int);        // 同 LLVBARS
void CONSTLAST(const FnCtx&, const Arg*, int, float*, int);      // 取最后一根
void AVEDEV(const FnCtx&, const Arg*, int, float*, int);     // 平均绝对偏差
void BETA(const FnCtx&, const Arg*, int, float*, int);       // 贝塔
void DEVSQ(const FnCtx&, const Arg*, int, float*, int);      // 偏差平方和
void STD(const FnCtx&, const Arg*, int, float*, int);        // 样本标准差
void STDP(const FnCtx&, const Arg*, int, float*, int);       // 总体标准差
void VAR(const FnCtx&, const Arg*, int, float*, int);        // 样本方差
void VARP(const FnCtx&, const Arg*, int, float*, int);       // 总体方差
void COVAR(const FnCtx&, const Arg*, int, float*, int);      // 协方差
void SLOPE(const FnCtx&, const Arg*, int, float*, int);      // 线性回归斜率
void FORCAST(const FnCtx&, const Arg*, int, float*, int);    // 线性回归预测
} // namespace stats

// ============================================================
// ④ 逻辑/条件（20）
// ============================================================
namespace logic {
void AND_(const FnCtx&, const Arg*, int, float*, int);        // A AND B
void OR_(const FnCtx&, const Arg*, int, float*, int);         // A OR B
void NOT_(const FnCtx&, const Arg*, int, float*, int);        // NOT A
void IF_(const FnCtx&, const Arg*, int, float*, int);         // IF(C,A,B)
void IFC(const FnCtx&, const Arg*, int, float*, int);         // 同 IF
void CROSS(const FnCtx&, const Arg*, int, float*, int);       // A 上穿 B
void LONGCROSS(const FnCtx&, const Arg*, int, float*, int);   // LONGCROSS(A,B,N)
void BETWEEN(const FnCtx&, const Arg*, int, float*, int);     // B <= A <= C
void COUNT(const FnCtx&, const Arg*, int, float*, int);       // COUNT(COND,N)
void SUM(const FnCtx&, const Arg*, int, float*, int);         // SUM(X,N)
void EVERY(const FnCtx&, const Arg*, int, float*, int);       // 连续 N 根成立
void EXIST(const FnCtx&, const Arg*, int, float*, int);       // N 根内存在成立
void FILTER(const FnCtx&, const Arg*, int, float*, int);      // 信号过滤
void RANGE(const FnCtx&, const Arg*, int, float*, int);       // 同 BETWEEN
void UPNDAY(const FnCtx&, const Arg*, int, float*, int);      // 连涨 N
void DOWNNDAY(const FnCtx&, const Arg*, int, float*, int);    // 连跌 N
void NDAY(const FnCtx&, const Arg*, int, float*, int);        // X 连续 N 根 > Y
void DRAWNULL(const FnCtx&, const Arg*, int, float*, int);    // 恒 NaN
void MAX_(const FnCtx&, const Arg*, int, float*, int);        // 逐点最大
void MIN_(const FnCtx&, const Arg*, int, float*, int);        // 逐点最小
} // namespace logic

// ============================================================
// ⑤ 数学（19）
// ============================================================
namespace math {
void ABS(const FnCtx&, const Arg*, int, float*, int);
void ACOS(const FnCtx&, const Arg*, int, float*, int);
void ASIN(const FnCtx&, const Arg*, int, float*, int);
void ATAN(const FnCtx&, const Arg*, int, float*, int);
void COS(const FnCtx&, const Arg*, int, float*, int);
void SIN(const FnCtx&, const Arg*, int, float*, int);
void TAN(const FnCtx&, const Arg*, int, float*, int);
void EXP(const FnCtx&, const Arg*, int, float*, int);
void LOG(const FnCtx&, const Arg*, int, float*, int);       // 自然对数
void SQRT(const FnCtx&, const Arg*, int, float*, int);
void POW(const FnCtx&, const Arg*, int, float*, int);       // POW(X,N)
void MOD(const FnCtx&, const Arg*, int, float*, int);       // MOD(X,N)
void INTPART(const FnCtx&, const Arg*, int, float*, int);   // 取整（向零）
void CEILING(const FnCtx&, const Arg*, int, float*, int);   // 向上取整
void FLOOR(const FnCtx&, const Arg*, int, float*, int);     // 向下取整
void SIGN(const FnCtx&, const Arg*, int, float*, int);      // 符号
void ROUND(const FnCtx&, const Arg*, int, float*, int);     // 四舍五入
void REVERSE(const FnCtx&, const Arg*, int, float*, int);   // 反向（取负）
void SGN(const FnCtx&, const Arg*, int, float*, int);       // 同 SIGN
} // namespace math

// ============================================================
// P2 指标（全部用 P1 的基础函数组合实现）
// 提供两种接口：
//   1) CalcXXX(...)  —— C++ 直接调用，返回结构体（多线一次拿全）
//   2) fn::XXX_YYY   —— 单子线 FnImpl，注册后可按名字调用
// ============================================================
namespace ind {

struct MACDResult { Series dif, dea, bar; };
struct KDJResult  { Series k, d, j; };
struct BOLLResult { Series up, mid, dn; };
struct DMIResult  { Series pdi, mdi, adx, adxr; };
struct MTMResult  { Series mtm, ma; };
struct ROCResult  { Series roc, ma; };
struct PSYResult  { Series psy, ma; };
struct TRIXResult { Series trix, ma; };
struct BRARResult { Series br, ar; };

MACDResult CalcMACD(const FnCtx&, float fast = 12.f, float slow = 26.f, float signal = 9.f);
KDJResult  CalcKDJ(const FnCtx&, float n = 9.f, float m1 = 3.f, float m2 = 3.f);
BOLLResult CalcBOLL(const FnCtx&, float n = 20.f, float p = 2.f);
DMIResult  CalcDMI(const FnCtx&, float n = 14.f, float m = 6.f);
MTMResult  CalcMTM(const FnCtx&, float n = 12.f, float m = 6.f);
ROCResult  CalcROC(const FnCtx&, float n = 12.f, float m = 6.f);
PSYResult  CalcPSY(const FnCtx&, float n = 12.f, float m = 6.f);
TRIXResult CalcTRIX(const FnCtx&, float n = 12.f, float m = 9.f);
BRARResult CalcBRAR(const FnCtx&, float n = 26.f);

Series RSI(const FnCtx&, float n = 14.f);
Series BIAS(const FnCtx&, float n = 6.f);
Series OBV(const FnCtx&);
Series CCI(const FnCtx&, float n = 14.f);
Series ATR(const FnCtx&, float n = 14.f);
Series WR(const FnCtx&, float n = 10.f);
Series CR(const FnCtx&, float n = 26.f);
Series WVAD(const FnCtx&, float n = 24.f);
Series EMV(const FnCtx&, float n = 14.f);

// 子线 FnImpl（注册用）
namespace fn {
void MACD_DIF(const FnCtx&, const Arg*, int, float*, int);
void MACD_DEA(const FnCtx&, const Arg*, int, float*, int);
void MACD_BAR(const FnCtx&, const Arg*, int, float*, int);
void KDJ_K(const FnCtx&, const Arg*, int, float*, int);
void KDJ_D(const FnCtx&, const Arg*, int, float*, int);
void KDJ_J(const FnCtx&, const Arg*, int, float*, int);
void BOLL_UP(const FnCtx&, const Arg*, int, float*, int);
void BOLL_MID(const FnCtx&, const Arg*, int, float*, int);
void BOLL_DN(const FnCtx&, const Arg*, int, float*, int);
void DMI_PDI(const FnCtx&, const Arg*, int, float*, int);
void DMI_MDI(const FnCtx&, const Arg*, int, float*, int);
void DMI_ADX(const FnCtx&, const Arg*, int, float*, int);
void DMI_ADXR(const FnCtx&, const Arg*, int, float*, int);
void RSI(const FnCtx&, const Arg*, int, float*, int);
void BIAS(const FnCtx&, const Arg*, int, float*, int);
void OBV(const FnCtx&, const Arg*, int, float*, int);
void CCI(const FnCtx&, const Arg*, int, float*, int);
void ATR(const FnCtx&, const Arg*, int, float*, int);
void WR(const FnCtx&, const Arg*, int, float*, int);
void TRIX_TRIX(const FnCtx&, const Arg*, int, float*, int);
void TRIX_MA(const FnCtx&, const Arg*, int, float*, int);
void ROC(const FnCtx&, const Arg*, int, float*, int);
void ROC_MA(const FnCtx&, const Arg*, int, float*, int);
void MTM(const FnCtx&, const Arg*, int, float*, int);
void MTM_MA(const FnCtx&, const Arg*, int, float*, int);
void PSY(const FnCtx&, const Arg*, int, float*, int);
void PSY_MA(const FnCtx&, const Arg*, int, float*, int);
void CR(const FnCtx&, const Arg*, int, float*, int);
void BR(const FnCtx&, const Arg*, int, float*, int);
void AR(const FnCtx&, const Arg*, int, float*, int);
void WVAD(const FnCtx&, const Arg*, int, float*, int);
void EMV(const FnCtx&, const Arg*, int, float*, int);
} // namespace fn

} // namespace ind

} // namespace formula
