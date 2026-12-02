#pragma once
// ============================================================
// 筹码分布（CYQ）核心计算
// ------------------------------------------------------------
// 算法搬自 tests/chip_verify.cpp 的 ChipDistribution 算法（三角分布投放 + 换手率衰减递推），
// 改动在输入层与两处正确性修正：
//   1) 喂入列式 Frame + 逐日流通股本（万股），用真实换手率做时间衰减；
//   2) 支持 as_of（截止到第几根），让筹码随光标/日期变动，而非永远钉在最后一根；
//   3) 显示区间取"真实筹码有效支撑"（0.1%~99.9% 分位），不再用整段历史高低点，
//      否则 6~62 元的 150 行里 80% 是空气，视觉上又空又稀。
//
// 关键口径（来自 10_ §7.4 / §7.3）：
//   * h = volume / (float_shares_wan * 10000)，与 HSL 完全同口径；
//   * h 兜底：仅当 h<=0（停牌/无成交）时按 1% 衰减，避免分布冻结；
//     真实低换手（0<h<0.01）必须保留真值，否则破坏守恒；
//   * 回溯窗口按衰减权重 w<1e-8 自动截断，等价全历史、但复杂度与窗口成正比。
// ============================================================
#include <vector>
#include <string>
#include "KLineData.h"   // Frame

namespace cost_distribution {

// ============================================================
// CYQ 参数（全部对齐通达信，来源 10_ §7.2 类字段地图 + cbset.dat 默认值）
//   +0x0668  换手衰减系数   → decay_coef，默认 1.0（可调范围 0.1 ~ 10）
//   +0x066c  分布类型       → dist_type，0=平均(矩形) / 1=三角形，默认 1
//   +0x0710  显示模式       → display_mode，0=单一分布 / 1=N周期前成本 / 2=N周期内成本
//   6×short  周期           → periods，默认 {10,5,20,30,60,100}
// ============================================================
struct CostParams {
    float decay_coef   = 1.0f;      // 换手衰减系数：h = vol * decay_coef / 流通股本
    int   dist_type    = 1;         // 0 = 平均(矩形)分布；1 = 三角形分布（通达信默认）
    int   display_mode = 0;         // 0 = 单一分布；1 = N周期前成本；2 = N周期内成本
    int   periods[6]   = {10, 5, 20, 30, 60, 100};   // 移动筹码 6 条序列的周期
};

// 移动筹码分布的一条序列（§7.6）
struct CostSeries {
    bool  ok = false;
    int   period = 0;
    int   mode   = 0;               // 1 = N周期前成本（减法回退）；2 = N周期内成本（加法累积）
    std::vector<double> dist;       // 该序列的桶分布
    double ratio = 0.0;             // 该序列筹码量 / 主分布筹码量
};

// 分布计算结果（供右侧绘制 + 信息面板）
struct CostResult {
    bool  ok = false;
    int   as_of = -1;                       // 计算截止的数据索引（= 光标所在根，-1 表示无）
    float as_of_close = 0.f;                // 截止日收盘价（画"当前价"虚线用）
    float minP = 0.f, maxP = 0.f;           // 显示价格区间（真实筹码有效支撑，不是整段历史）
    int   rows = 0;                          // 降采样行数（≤150）
    std::vector<double> row_dist;            // 每行筹码量（股），长度 rows
    std::vector<float>  row_price;           // 每行中心价（元），长度 rows
    double peak = 0.0;                       // 横向归一化分母（最大行筹码量）
    double total_chips = 0.0;                // 全区间筹码总量（股）= Σdist；守恒校验用。
                                             // 注意 row_dist 只保留显示区间（约 99.8%），不能当分母。

    // ---- 派生统计（信息面板用）----
    float avg_cost = 0.f;                   // = Cost(50) 中位成本（不是加权均值，见 10_ §7.7）
    float winner_now = 0.f;                 // = Winner(as_of_close) 获利比例
    float cost5 = 0.f, cost95 = 0.f;        // 90% 成本区间
    float cost15 = 0.f, cost85 = 0.f;       // 70% 成本区间
    float concentration90 = 0.f;            // (90%区间跨档数)/(总档数)（通达信界面口径）
    float concentration70 = 0.f;            // (70%区间跨档数)/(总档数)（通达信界面口径）
};

class CostDistribution {
public:
    // frame: 列式行情（high/low/close 为 float，volume 为 double）
    // float_shares_wan: 与 frame 等长，逐日流通股本（万股）；缺失填 0
    // as_of: 截止到的数据索引（含）；<0 或越界 → 取最后一根
    // vis_lo/vis_hi: 主图可见价格轴（ChartView::PriceMin/Max）。给了就只在这段内采样，
    //   使分行分辨率跟随缩放（默认 120 根视图里 ≈ 1 分/行，与通达信同细度）；
    //   传 0/0 或与筹码支撑无交集则退回"筹码有效支撑"。
    // panel_px: 主图窗格像素高。界面层算法用它决定低价股是否切到 0.001 元精度
    //   （反汇编 §7.3.1：hi0+1 < 面板像素高 → res=1000）。默认 600，够用。
    // 输出写入 out；成功返回 true
    bool Build(const Frame& frame, const std::vector<float>& float_shares_wan,
               CostResult& out, int as_of = -1, float vis_lo = 0.f, float vis_hi = 0.f,
               int panel_px = 600, const CostParams& params = CostParams{});

    // 移动筹码分布的一条序列（§7.6）。必须先成功调用 Build（复用同一套桶网格与主分布）。
    // mode 1 = N周期前成本：主分布减去最近 N 根的加权贡献（减法回退，逐桶夹 >= 0）
    // mode 2 = N周期内成本：只把最近 N 根按衰减权重累加
    bool BuildSeries(const Frame& frame, const std::vector<float>& float_shares_wan,
                     int as_of, int period, int mode,
                     const CostParams& params, CostSeries& out);

    // 任意价格处的获利比例（0~1）；需先成功调用 Build（依赖内部桶分布）。
    // 与通达信"获利比例/获利盘"同口径：价格 <= price 的筹码占比。
    float WinnerAt(float price) const { return (float)Winner(price); }

private:
    // ---- 桶网格：复刻界面层 TdxW.exe（反汇编 §7.3.1），**与公式层 TCalc64 不同** ----
    //   lo 恒为 0；桶轴按最高价切成 ≈1000 份；桶宽 = div/res。
    //   例：宇树科技首日最高 1100 → hi0=110000, div=111, 桶宽 1.11 元
    //   （通达信显示的 856.92/709.29/1034.52 全是 1.11 的整数倍，即证据）。
    int    pscale_  = 100;      // 单位基准：100（0.01 元）或 1000（0.001 元）
    int    div_     = 1;        // 桶合并系数
    int    hi0_     = 0;        // 最高价（pscale_ 单位）
    int    n_       = 0;        // 桶数
    float  maxP_    = 0.f;      // 最高价（集中度分母）
    double bucket_w_ = 0.01;    // 每桶价格宽
    std::vector<double> dist_;

    int BucketOf(float price) const {
        int b = (int)((price * 100.0f + 0.503f) / (float)div_);
        return b < 0 ? 0 : (b >= n_ ? n_ - 1 : b);
    }
    float PriceOfBin(int k) const { return (float)((double)k * bucket_w_); }

    double Total() const;
    double Winner(float price) const;
    float  Cost(double percent) const;
};

} // namespace cost_distribution
