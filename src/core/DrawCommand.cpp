#include "DrawCommand.h"
#include "ChartView.h"
#include "platform/Types.h"
#include "Renderer.h"
#include <algorithm>
#include <cmath>

namespace drawcmd {

// 数值 → 像素。
// 注意：这里刻意保留与「迁移前」完全相同的两种写法：
//   主图  走 ChartView::PriceToY（与缩放/价格轴同源）
//   子图  走 bottom - (v-vmin)/range*(bottom-top)
// 两者数学等价但浮点舍入可能差 1ULP。为保证迁移后逐像素一致，先不做统一；
// 后续要统一时，改完必须用 --dump + compare_shots.py 复验。
float PaneMapping::ValueToY(float value) const {
    if (view != nullptr) return view->PriceToY(value);
    float range = vmax - vmin;
    if (range <= 0.f) range = 1.f;
    return bottom - (value - vmin) / range * (bottom - top);
}

float PaneMapping::YToValue(float y) const {
    const float range = vmax - vmin;
    const float height = bottom - top;
    if (range <= 0.f || height <= 0.f) return vmin;
    return vmin + (bottom - y) / height * range;
}

namespace {

// 一条 K 线序列
void DrawKLineSeries(Renderer& renderer, const DrawCommand& command,
                     const PaneMapping& mapping, int first_index, int last_index) {
    if (command.values.bars == nullptr) return;
    const KLineSeries& bars = *command.values.bars;
    const int count = (int)bars.size();
    if (count <= 0) return;

    const int from = (first_index > 0) ? first_index : 0;
    const int to   = (last_index < count - 1) ? last_index : count - 1;

    for (int i = from; i <= to; ++i) {
        if (command.mask != nullptr && command.mask[i] == 0) continue;
        const Bar& bar = bars[(size_t)i];
        renderer.DrawKLine(mapping.IndexToX((float)i),
                           mapping.ValueToY(bar.open),
                           mapping.ValueToY(bar.close),
                           mapping.ValueToY(bar.high),
                           mapping.ValueToY(bar.low),
                           command.style.bar_width,
                           command.style.color,
                           command.style.color2,
                           command.style.hollow);
    }
}

// 一条折线（遇 NaN 断点）
void DrawLineSeries(Renderer& renderer, const DrawCommand& command,
                    const PaneMapping& mapping, int first_index, int last_index) {
    const float* values = command.values.y1;
    const int count = command.values.count;
    if (values == nullptr || count <= 0) return;

    int from = (first_index > 0) ? first_index : 0;
    int to   = (last_index < count - 1) ? last_index : count - 1;
    // 折线端点稀疏（如缠论的笔）时，可见区内可能只有 0~1 个端点 → 画不出。
    // 向两侧各延伸"最近的一个有效点"，让跨可见区边界的段也能画出来（多余部分由 clip 裁掉）。
    for (int i = from - 1; i >= 0; --i) {
        if (IsValid(values[i])) { from = i; break; }
    }
    for (int i = to + 1; i < count; ++i) {
        if (IsValid(values[i])) { to = i; break; }
    }

    std::vector<plat::Point> points;
    points.reserve((size_t)((to - from > 0) ? to - from + 1 : 1));
    for (int i = from; i <= to; ++i) {
        if (!IsValid(values[i])) continue;
        points.push_back(plat::Point{ mapping.IndexToX((float)i), mapping.ValueToY(values[i]) });
    }
    renderer.DrawPolyline(points, command.style.color, command.style.stroke);
}

// 一条竖柱序列（从 values.y2 或 style.baseline 长到 values.y1）
// hollow = true 时只描边（对应通达信 STICKLINE 的 EMPTY=1）
void DrawBarSeries(Renderer& renderer, const DrawCommand& command,
                   const PaneMapping& mapping, int first_index, int last_index) {
    const float* values = command.values.y1;
    const int count = command.values.count;
    if (values == nullptr || count <= 0) return;

    const int from = (first_index > 0) ? first_index : 0;
    const int to   = (last_index < count - 1) ? last_index : count - 1;

    const float width = (command.style.bar_ratio > 0.f)
                            ? mapping.bar_spacing * command.style.bar_ratio
                            : command.style.bar_width;
    // 柱宽：调用方给定（通达信 CChartBarSerie::GetBarRectangle 反编译：柱宽 = 半个 X 间距），
    // 这里不再额外每侧收 1px —— 两次收缩会把柱子压成 1px 细线。
    const float half = std::max(0.5f, width * 0.5f);
    const float y_base_const = mapping.ValueToY(command.style.baseline);

    for (int i = from; i <= to; ++i) {
        if (command.mask != nullptr && command.mask[i] == 0) continue;
        if (!IsValid(values[i])) continue;

        const float y_base = (command.values.y2 != nullptr)
                                 ? mapping.ValueToY(command.values.y2[i])
                                 : y_base_const;

        const float y_value = mapping.ValueToY(values[i]);
        float top    = (y_value < y_base) ? y_value : y_base;
        float bottom = (y_value < y_base) ? y_base : y_value;
        if (bottom - top < command.style.min_height) bottom = top + command.style.min_height;

        // 取色语义：color_index = 1（涨 / 正值）→ 主色 style.color；0 → 次色 style.color2
        const bool is_up =
            !(command.color_index != nullptr && command.color_index[i] == 0);
        const plat::Color color =
            is_up ? command.style.color : command.style.color2;

        const float cx = mapping.IndexToX((float)i);
        // 空心条件：hollow_up 仅让"涨柱"空心（对齐 K 线阳线空心）；hollow 为整列空心（STICKLINE EMPTY）。
        const bool draw_hollow = command.style.hollow || (command.style.hollow_up && is_up);
        if (draw_hollow) {
            // 空心柱：先把内部擦成背景色，再描边。
            // 否则空心柱叠在同位置的实心柱上时，内部仍保留底层实心色 → 看着跟实心一样。
            if (command.style.hollow_bg.a > 0.f)
                renderer.FillRect(cx - half, top, cx + half, bottom, command.style.hollow_bg);
            renderer.DrawRect(cx - half, top, cx + half, bottom, color, 1.f);
        } else {
            renderer.FillRect(cx - half, top, cx + half, bottom, color);
        }
    }
}

// 数据坐标圆点序列（对应 DRAWICON）
void DrawDotSeries(Renderer& renderer, const DrawCommand& command,
                   const PaneMapping& mapping, int first_index, int last_index) {
    const float* values = command.values.y1;
    const int count = command.values.count;
    if (values == nullptr || count <= 0) return;

    const int from = (first_index > 0) ? first_index : 0;
    const int to   = (last_index < count - 1) ? last_index : count - 1;

    for (int i = from; i <= to; ++i) {
        if (command.mask != nullptr && command.mask[i] == 0) continue;
        if (!IsValid(values[i])) continue;
        // 逐根选色：color_index[i]==0 → 次色(color2)，否则主色(color)
        // （对齐 BarV：0 取 color2，非 0 取 color）。SAR 用以区分红/绿小圆圈。
        const plat::Color color =
            (command.color_index != nullptr && command.color_index[i] == 0)
                ? command.style.color2
                : command.style.color;
        renderer.FillCircle(mapping.IndexToX((float)i), mapping.ValueToY(values[i]),
                            command.style.radius, color);
    }
}

// 数据坐标文字序列（对应 DRAWTEXT）：条件成立的每根画一次
void DrawTextSeries(Renderer& renderer, const DrawCommand& command,
                    const PaneMapping& mapping, int first_index, int last_index) {
    const float* values = command.values.y1;
    const int count = command.values.count;
    if (values == nullptr || command.text == nullptr || count <= 0) return;

    const int from = (first_index > 0) ? first_index : 0;
    const int to   = (last_index < count - 1) ? last_index : count - 1;

    for (int i = from; i <= to; ++i) {
        if (command.mask != nullptr && command.mask[i] == 0) continue;
        if (!IsValid(values[i])) continue;
        const float x = mapping.IndexToX((float)i) + command.text_x;
        const float y = mapping.ValueToY(values[i]) + command.text_y;
        renderer.DrawTextAt(x, y, command.text, command.style.color);
    }
}

} // namespace

void Execute(Renderer& renderer, const std::vector<DrawCommand>& commands,
             const PaneMapping* panes, int pane_count,
             int first_index, int last_index) {
    for (const DrawCommand& command : commands) {
        const PaneMapping* mapping =
            (panes != nullptr && command.pane >= 0 && command.pane < pane_count)
                ? &panes[command.pane]
                : nullptr;

        switch (command.prim) {
        case Prim::None:
            break;

        case Prim::ClipPush:
            renderer.PushClip(command.rect[0], command.rect[1],
                              command.rect[2], command.rect[3]);
            break;

        case Prim::ClipPop:
            renderer.PopClip();
            break;

        case Prim::KLine:
            if (mapping != nullptr)
                DrawKLineSeries(renderer, command, *mapping, first_index, last_index);
            break;

        case Prim::Line:
            if (mapping != nullptr)
                DrawLineSeries(renderer, command, *mapping, first_index, last_index);
            break;

        case Prim::BarV:
            if (mapping != nullptr)
                DrawBarSeries(renderer, command, *mapping, first_index, last_index);
            break;

        case Prim::Dot:
            if (mapping != nullptr)
                DrawDotSeries(renderer, command, *mapping, first_index, last_index);
            break;

        case Prim::TextXY:
            if (mapping != nullptr)
                DrawTextSeries(renderer, command, *mapping, first_index, last_index);
            break;

        case Prim::LineSeg:
            renderer.DrawLine(command.rect[0], command.rect[1],
                              command.rect[2], command.rect[3],
                              command.style.color, command.style.stroke, command.style.dash);
            break;

        case Prim::FillRect:
            renderer.FillRect(command.rect[0], command.rect[1],
                              command.rect[2], command.rect[3], command.style.color);
            break;

        case Prim::StrokeRect:
            renderer.DrawRect(command.rect[0], command.rect[1],
                              command.rect[2], command.rect[3],
                              command.style.color, command.style.stroke);
            break;

        case Prim::Text:
            renderer.DrawTextAt(command.text_x, command.text_y, command.text,
                                command.style.color);
            break;
        }
    }
}

} // namespace drawcmd
