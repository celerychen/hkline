#pragma once
#include <vector>

// ZigZag 之字转向 —— 离散结构类指标，只用 O/H/L/C（转折点终点取 close），内部全程 float。
//
// 流程（与 Python 实现逐条对齐）：
//   1) 扫描 Pivot：i in [depth, n-depth)，highs[i] >= max(highs[i-depth..i+depth]) 记为 pivot high；
//      lows[i] <= min(lows[i-depth..i+depth]) 记为 pivot low（同一根可同时命中，high 在前）。
//   2) 按索引合并，依次确认转折点：异型且价格变动百分比 >= deviation 才接纳；
//      同型则仅在更极端时替换末点（不看距离）。
//   3) Backstep：相邻点索引距离 <= backstep 时保留更极端者。
//   4) 补起始极值点：首个点为 high 则在其之前取最低 low，反之取最高 high。
//   5) 补末端暂定点：以最后一根 close 作为 tentative 点，极端则替换末点。
enum class ZigZagType { kHigh = 0, kLow = 1, kTentative = 2 };

struct ZigZagPoint {
    int index = -1;
    float price = 0.f;
    ZigZagType type = ZigZagType::kHigh;
    bool tentative = false;
};

struct ZigZagResult {
    std::vector<ZigZagPoint> points;  // 转折点序列（按索引升序，末端含 tentative 点）
    std::vector<float> zigzag;        // 逐根：转折点价格，其余 NaN
    std::vector<float> tentative;     // 逐根：1=未确认（仅 tentative 点），0=已确认
    // 逐根：+1=下一转折向上（Python 'up'），-1=向下（Python 'down'），其余（含最后一点）NaN
    std::vector<float> direction;
};

ZigZagResult compute_zigzag(const std::vector<float>& high,
                            const std::vector<float>& low,
                            const std::vector<float>& close,
                            int depth,
                            float deviation,
                            int backstep);
