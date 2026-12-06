#pragma once
// 数据层：K 线结构 + 指标声明
// 对齐通达信 CChartCandlestickSerie::AddPoint(double x5) 的语义：
//   参数顺序 = (time, low, high, open, close)
// 数值一律 float（遵循本机编码规范）；时间戳用 int64 避免精度丢失。
#include <cstdint>
#include <vector>
#include <string>
#include <limits>
#include <cstdio>
#include <cmath>

// 参考 C++ 指标库的数据帧（列式 SoA）。搬自 src/indicators/fiv_ts/ohlc.h。
#include "indicators/fiv_ts/ohlc.h"

struct Bar {
    int64_t time   = 0;   // K 线时间（Unix 秒 / YYYYMMDDHHMM 自定）
    float   open   = 0.f;
    float   high   = 0.f;
    float   low    = 0.f;
    float   close  = 0.f;
    // 成交量/成交额用 double：对齐参考库 cpp/ohlc.h 的 Frame 规范（volume/amount 为 double）。
    // 理由：通达信原始成交量是整数"股"，2026 年单日已达 5.5e10，
    // float32 只能精确表示到 1.67e7（2^24），用 float 会直接丢掉低位。
    double  volume = 0.0;   // 成交量（股）
    double  amount = 0.0;   // 成交额（元）
};

using KLineSeries = std::vector<Bar>;

inline float NaNf() { return std::numeric_limits<float>::quiet_NaN(); }
inline bool  IsValid(float v) { return v == v; }   // NaN != NaN

// ============================================================
// 行式 Bar -> 列式 Frame（指标计算用）
//   * date 用 "YYYY-MM-DD" 字符串（对齐 csv::read_frame 读到的 CSV date 列格式）
//   * 价格列 float32、成交量/成交额列 float64（对齐参考库规范）
//   * amount 来自 Bar.amount（通达信 .day 有该字段；CSV 源为 0）
// 一次构造、随 MarketData 一起发布，避免每次调参都重建。
// ============================================================
inline Frame BuildFrame(const KLineSeries& bars) {
    Frame frame;
    const size_t count = bars.size();
    frame.date.reserve(count);
    frame.open.reserve(count);
    frame.high.reserve(count);
    frame.low.reserve(count);
    frame.close.reserve(count);
    frame.volume.reserve(count);
    frame.amount.reserve(count);

    for (size_t i = 0; i < count; ++i) {
        const Bar& bar = bars[i];
        const int64_t t = bar.time;
        char text[24];
        if (t > 100000000LL) {                       // YYYYMMDDHHMM（分钟线）
            std::snprintf(text, sizeof(text), "%04d-%02d-%02d %02d:%02d",
                          (int)(t / 100000000LL), (int)((t / 1000000LL) % 100),
                          (int)((t / 10000LL) % 100), (int)((t / 100LL) % 100), (int)(t % 100));
        } else {                                     // YYYYMMDD（日线）
            std::snprintf(text, sizeof(text), "%04d-%02d-%02d",
                          (int)(t / 10000), (int)((t / 100) % 100), (int)(t % 100));
        }
        frame.date.emplace_back(text);
        frame.open.push_back(bar.open);
        frame.high.push_back(bar.high);
        frame.low.push_back(bar.low);
        frame.close.push_back(bar.close);
        frame.volume.push_back((double)bar.volume);
        frame.amount.push_back(bar.amount);
    }
    return frame;
}

// 校验 frame 与 bars 一致（首/四分位/中位/四分之三/尾 共 5 个探针点）。
// 阶段 1 验收用：列式帧必须逐值等于行式源。
inline bool VerifyFrame(const KLineSeries& bars, const Frame& frame) {
    if (bars.size() != frame.date.size()) return false;
    if (bars.size() != frame.close.size()) return false;
    if (bars.size() != frame.volume.size()) return false;
    if (bars.empty()) return true;

    const size_t count = bars.size();
    const size_t probes[5] = { 0, count / 4, count / 2, (3 * count) / 4, count - 1 };
    for (int k = 0; k < 5; ++k) {
        const size_t idx = probes[k];
        if (frame.open[idx]   != bars[idx].open)   return false;
        if (frame.high[idx]   != bars[idx].high)   return false;
        if (frame.low[idx]    != bars[idx].low)    return false;
        if (frame.close[idx]  != bars[idx].close)  return false;
        if (frame.volume[idx] != (double)bars[idx].volume) return false;

        char expect[24];
        const int64_t t = bars[idx].time;
        if (t > 100000000LL) {
            std::snprintf(expect, sizeof(expect), "%04d-%02d-%02d %02d:%02d",
                          (int)(t / 100000000LL), (int)((t / 1000000LL) % 100),
                          (int)((t / 10000LL) % 100), (int)((t / 100LL) % 100), (int)(t % 100));
        } else {
            std::snprintf(expect, sizeof(expect), "%04d-%02d-%02d",
                          (int)(t / 10000), (int)((t / 100) % 100), (int)(t % 100));
        }
        if (frame.date[idx] != expect) return false;
    }
    return true;
}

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

// cross —— 通用「上穿」判定（先做差再判符号，不直接比大小）。调用方保证 i >= 1。
//   a 在 i 处上穿 b ⇔ (a-b) 由负转正，即上一根差 < 0 且当前根差 > 0。
//   「取 2 位小数 + 严格不等号」等价于把差与 ±0.005 比较（round2(d)<0 ⇔ d<-0.005，
//   round2(d)>0 ⇔ d>0.005），故省去 round/除法；纯 float，NaN 比较恒为 false 自动落空。
//   死叉 = cross(b, a, i)（交换两条序列的位置）。
inline bool cross(const std::vector<float>& a, const std::vector<float>& b, size_t i) {
    return (a[i - 1] - b[i - 1]) < -0.005f && (a[i] - b[i]) > 0.005f;
}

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
