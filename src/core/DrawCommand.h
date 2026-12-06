#pragma once
// 绘图指令中间层（落地《04_绘图指令中间层设计.md》）
// ------------------------------------------------------------
// 一条指令 = 条件 + 图元 + 几何 + 样式 + 归属
//   * 几何用「数据坐标」（索引 + 数值），执行时才变换成像素
//     → 缩放/平移时指令不需要重建，只重算映射
//   * 一条指令管一个序列（不是每根 K 线一条），指令数量与 K 线数解耦
//   * 条件用 mask（每根 1 个字节）→ 同构于通达信公式的布尔序列
//
// 与 04 文档的一处落地调整（有意为之）：
//   04 里设计成「按 z 排序后执行」。实测发现 per-pane 裁剪 + 跨 pane 的装饰（网格/坐标轴/
//   分隔线）会让 z 分组排序打乱原本的画家顺序，导致画面细微变化。所以这里改成
//   **按列表顺序回放的显示列表（display list）**，并把裁剪也做成指令（ClipPush/ClipPop），
//   整个命令流就是一份可完整重放的绘制记录 —— 这样"迁移前后逐像素一致"可以被严格保证。
//   z 字段保留为语义标注（Z_*），供后续做显隐/重排使用。
#include "platform/Types.h"
#include <vector>
#include "KLineData.h"

class Renderer;
class ChartView;

namespace drawcmd {

enum class Prim {
    None = 0,
    ClipPush,      // 开裁剪：rect = {l, t, r, b}
    ClipPop,       // 关裁剪
    KLine,         // 蜡烛：几何取 values.bars 的 O/H/L/C
    Line,          // 折线：values.y1（NaN 断点）
    BarV,          // 竖柱：values.y1 → values.y2（为空则 style.baseline）
    Dot,           // 数据坐标圆点：text_x = 索引，values.y1 = 数值
    TextXY,        // 数据坐标文字：text_x = 索引，values.y1 = 数值
    LineSeg,       // 屏幕坐标线段：rect = {x1, y1, x2, y2}
    FillRect,      // 屏幕坐标填充矩形：rect = {l, t, r, b}
    StrokeRect,    // 屏幕坐标描边矩形
    Text,          // 屏幕坐标文字：text / text_x / text_y
};

// z 层语义标注（不参与排序，仅用于说明与后续显隐控制）
enum ZLayer {
    Z_BACKGROUND = 0,
    Z_GRID       = 1,
    Z_SERIES     = 2,
    Z_KLINE      = 3,
    Z_OVERLAY    = 4,
    Z_CURSOR     = 5,
};

// 一个 pane 的坐标映射
struct PaneMapping {
    float x_origin    = 0.f;    // 索引 0 的像素 X（= ChartView::IndexToX(0)）
    float bar_spacing = 1.f;    // 每个索引的像素宽度
    float top = 0.f;
    float bottom = 0.f;
    float vmin = 0.f;
    float vmax = 1.f;
    const ChartView* view = nullptr;   // 非空 → 数值轴走 view->PriceToY（主图，与缩放层同源）

    float IndexToX(float index) const { return x_origin + index * bar_spacing; }
    float ValueToY(float value) const;
    // 由像素 Y 反解数值（副图 Y 轴刻度用；与 ValueToY 互逆）
    float YToValue(float y) const;
};

struct Values {
    const float*      y1   = nullptr;
    const float*      y2   = nullptr;
    const float*      y3   = nullptr;
    const float*      y4   = nullptr;
    int               count = 0;
    const KLineSeries* bars = nullptr;   // KLine 专用：零拷贝直接读 Bar
};

struct Style {
    plat::Color color    = { 1.f, 1.f, 1.f, 1.f };   // 主色：涨 / 正 / 线色
    plat::Color color2   = { 1.f, 1.f, 1.f, 1.f };   // 次色：跌 / 负
    float bar_width  = 1.f;    // 柱宽 / 蜡烛体宽（像素）
    float bar_ratio  = 0.f;    // >0 时按 bar_spacing 的比例算宽（数据空间表达，如 STICKLINE 的 WIDTH）
    float stroke     = 1.f;    // 线宽
    float dash       = 0.f;    // 虚线段长（像素）；0 = 实线（SuperTrend 的阶梯虚线用）
    float baseline   = 0.f;    // BarV 的基准值（数据坐标；values.y2 非空时优先用 y2）
    float min_height = 0.f;    // BarV 最小像素高度（MACD 柱用 1，避免 0 值不可见）
    float radius     = 3.f;    // Dot 半径（像素）
    bool  hollow     = true;   // 阳线空心 / 柱空心（整列统一，STICKLINE 的 EMPTY=1 用）
    bool  hollow_up  = false;  // 仅"涨柱"空心（color_index≠0 的那根描边、其余实心）；成交量柱对齐 K 线阳线空心
    bool  stroke_only = false; // StrokeRect 用
    // 空心柱的内部填充色（alpha>0 时：先用它填掉内部，再描边）。
    // 通达信里 STICKLINE 的 EMPTY=1 柱是独立空心矩形；我们若把空心柱叠在实心柱上，
    // 只描边会保留底层实心色 → 看起来仍是实心，故需要先擦成背景色。
    plat::Color hollow_bg = { 0.f, 0.f, 0.f, 0.f };
};

struct DrawCommand {
    Prim     prim = Prim::None;
    int      pane = 0;                  // 取哪个 PaneMapping
    int      z    = Z_SERIES;           // 语义标注
    Values   values;
    Style    style;
    const uint8_t* mask        = nullptr;   // 条件：0 → 跳过该根
    const uint8_t* color_index = nullptr;   // 每根取色：0 → style.color，1 → style.color2
    float    rect[4]  = { 0.f, 0.f, 0.f, 0.f };
    const wchar_t* text = nullptr;
    float    text_x = 0.f;
    float    text_y = 0.f;
};

// 回放整个命令流。first/last 为可见索引范围（只影响按序列遍历的图元）
void Execute(Renderer& renderer, const std::vector<DrawCommand>& commands,
             const PaneMapping* panes, int pane_count,
             int first_index, int last_index);

} // namespace drawcmd
