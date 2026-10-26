#pragma once
// 数据层：K 线结构 + 指标声明
// 对齐通达信 CChartCandlestickSerie::AddPoint(double x5) 的语义：
//   参数顺序 = (time, low, high, open, close)
// 数值一律 float（遵循本机编码规范）；时间戳用 int64 避免精度丢失。
#include <cstdint>
#include <vector>
#include <string>
#include <limits>

struct Bar {
    int64_t time   = 0;   // K 线时间（Unix 秒 / YYYYMMDDHHMM 自定）
    float   open   = 0.f;
    float   high   = 0.f;
    float   low    = 0.f;
    float   close  = 0.f;
    float   volume = 0.f;
};

using KLineSeries = std::vector<Bar>;

inline float NaNf() { return std::numeric_limits<float>::quiet_NaN(); }
inline bool  IsValid(float v) { return v == v; }   // NaN != NaN

namespace indicator {

// 简单移动平均
std::vector<float> MA(const KLineSeries& bars, int period);
// 指数移动平均
std::vector<float> EMA(const KLineSeries& bars, int period);

struct MACDResult {
    std::vector<float> dif;   // DIF = EMA(fast) - EMA(slow)
    std::vector<float> dea;   // DEA = EMA(DIF, signal)
    std::vector<float> macd;  // MACD = 2 * (DIF - DEA)
};
MACDResult CalcMACD(const KLineSeries& bars, int fast = 12, int slow = 26, int signal = 9);

struct KDJResult {
    std::vector<float> k, d, j;
};
KDJResult CalcKDJ(const KLineSeries& bars, int n = 9, int m1 = 3, int m2 = 3);

// 相对强弱指标
std::vector<float> RSI(const KLineSeries& bars, int period = 14);

struct BOLLResult {
    std::vector<float> upper, mid, lower;
};
BOLLResult CalcBOLL(const KLineSeries& bars, int period = 20, float k = 2.f);

} // namespace indicator
