#include "Painter.h"
#include "CostDistribution.h"
#include "platform/fs_util.h"
#include "platform/Types.h"
#include "TdxDayLoader.h"               // tdx_day::IsIndexCode（指数时复权按钮置灰）
#include "SymbolIndex.h"                // symbol_index::NameOf（顶部显示标的名称）
#include "formula/host/FormulaHost.h"   // formula_host::FormulaState（用户公式 DSL 渲染）
#include "FormulaManager.h"             // 键盘精灵候选里的用户公式显示
#include "IndicatorManager.h"           // indicator_manager::LayoutPanes（每帧保证子图矩形与面板组成一致）
#include "render/BacktestPanes.h"       // 回测净值/回撤副图
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cwctype>
#include <algorithm>
#include <deque>

#ifdef _WIN32
#include <objbase.h>   // CoInitializeEx / CoUninitialize（DumpFrame 离屏导出用）
#endif

#ifndef _WIN32
#define localtime_s(tm, time) localtime_r((time), (tm))
#define COINIT_APARTMENTTHREADED 0
#define CoInitializeEx(a, b) ((void)0)
#define CoUninitialize() ((void)0)

template <size_t N, class... Args>
int swprintf_s(wchar_t (&buf)[N], const wchar_t* fmt, Args... args) {
    return swprintf(buf, N, fmt, args...);
}
template <class... Args>
int swprintf_s(wchar_t* buf, size_t size, const wchar_t* fmt, Args... args) {
    return swprintf(buf, size, fmt, args...);
}
#endif

namespace painter {

// ============================================================
// 绘图指令构造（中间层）
// ============================================================
static drawcmd::DrawCommand MakeFillRect(float l, float t, float r, float b,
                                         plat::Color color, int z) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::FillRect;
    command.z = z;
    command.rect[0] = l; command.rect[1] = t; command.rect[2] = r; command.rect[3] = b;
    command.style.color = color;
    return command;
}

static drawcmd::DrawCommand MakeStrokeRect(float l, float t, float r, float b,
                                           plat::Color color, float stroke, int z) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::StrokeRect;
    command.z = z;
    command.rect[0] = l; command.rect[1] = t; command.rect[2] = r; command.rect[3] = b;
    command.style.color = color;
    command.style.stroke = stroke;
    return command;
}

static drawcmd::DrawCommand MakeLineSeg(float x1, float y1, float x2, float y2,
                                        plat::Color color, int z) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::LineSeg;
    command.z = z;
    command.rect[0] = x1; command.rect[1] = y1; command.rect[2] = x2; command.rect[3] = y2;
    command.style.color = color;
    command.style.stroke = 1.f;
    return command;
}

// 虚线段（SuperTrend 的 ST 阶梯虚线用）
static drawcmd::DrawCommand MakeDashedLine(float x1, float y1, float x2, float y2,
                                            plat::Color color, float dash, float width, int z) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::LineSeg;
    command.z = z;
    command.rect[0] = x1; command.rect[1] = y1; command.rect[2] = x2; command.rect[3] = y2;
    command.style.color = color;
    command.style.stroke = width;
    command.style.dash = dash;
    return command;
}

static drawcmd::DrawCommand MakeText(float x, float y, const wchar_t* text,
                                     plat::Color color, int z) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::Text;
    command.z = z;
    command.text = text;
    command.text_x = x;
    command.text_y = y;
    command.style.color = color;
    return command;
}

static drawcmd::DrawCommand MakeClip(float l, float t, float r, float b) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::ClipPush;
    command.rect[0] = l; command.rect[1] = t; command.rect[2] = r; command.rect[3] = b;
    return command;
}

static drawcmd::DrawCommand MakeClipPop() {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::ClipPop;
    return command;
}

static drawcmd::DrawCommand MakeLineSeries(int pane, const std::vector<float>& values,
                                           plat::Color color) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::Line;
    command.pane = pane;
    command.z = drawcmd::Z_SERIES;
    command.values.y1 = values.empty() ? nullptr : values.data();
    command.values.count = (int)values.size();
    command.style.color = color;
    command.style.stroke = 1.f;
    return command;
}

// 数据坐标圆点序列（SAR 红/绿小圆圈用）：color_index 逐根选色（0→color2 绿 / 非0→color 红）
static drawcmd::DrawCommand MakeDot(int pane, const std::vector<float>& values,
                                   const std::vector<uint8_t>* color_index,
                                   const plat::Color& up_color,
                                   const plat::Color& down_color,
                                   float radius, int z) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::Dot;
    command.pane = pane;
    command.z = z;
    command.values.y1 = values.empty() ? nullptr : values.data();
    command.values.count = (int)values.size();
    command.style.color  = up_color;    // color_index 非 0 → 主色（涨/红）
    command.style.color2 = down_color;  // color_index == 0 → 次色（跌/绿）
    command.style.radius = radius;
    command.color_index = (color_index != nullptr && !color_index->empty())
                              ? color_index->data() : nullptr;
    return command;
}

static drawcmd::DrawCommand MakeBarSeries(int pane, const float* values, int count,
                                          const uint8_t* color_index, float bar_width,
                                          plat::Color up, plat::Color down,
                                          float baseline, float min_height,
                                          bool hollow = false, float bar_ratio = 0.f,
                                          plat::Color hollow_bg = plat::Color{ 0.f, 0.f, 0.f, 0.f },
                                          const float* base_series = nullptr) {
    drawcmd::DrawCommand command;
    command.prim = drawcmd::Prim::BarV;
    command.pane = pane;
    command.z = drawcmd::Z_SERIES;
    command.values.y1 = values;
    command.values.count = count;
    command.color_index = color_index;
    command.style.bar_width = bar_width;
    command.style.color = up;
    command.style.color2 = down;
    command.style.baseline = baseline;
    command.style.min_height = min_height;
    command.style.hollow = hollow;     // 空心（虚框）：STICKLINE 的 EMPTY≠0
    command.style.bar_ratio = bar_ratio;  // >0 时按柱距比例算宽（STICKLINE 的 WIDTH/10）
    command.style.hollow_bg = hollow_bg;   // 空心柱内部填充色（alpha>0 才擦）
    command.values.y2 = base_series;        // 柱体起点序列（STICKLINE 的 PRICE1，逐根）
    return command;
}

// 计算指标在可见区内的量程
static void ComputeRange(const indicator_catalog::Result& result, int first, int last,
                         float& vmin, float& vmax) {
    float low  = 1e30f;
    float high = -1e30f;
    for (const std::vector<float>& line : result.lines) {
        if (line.empty()) continue;
        const int from = (first > 0) ? first : 0;
        const int to   = (last < (int)line.size() - 1) ? last : (int)line.size() - 1;
        for (int i = from; i <= to; ++i) {
            const float value = line[(size_t)i];
            if (!IsValid(value)) continue;
            if (value < low)  low = value;
            if (value > high) high = value;
        }
    }

    if (result.fixed_range) {
        vmin = result.range_min;
        vmax = result.range_max;
        return;
    }
    if (low > high) { vmin = 0.f; vmax = 1.f; return; }   // 无有效值

    // 柱体起点序列（STICKLINE 的 PRICE1）也要纳入量程：起点低于终点的柱
    // （基准 0、终点 -86）若不计入，会被裁到量程外画到子图外面。
    for (size_t i = 0; i < result.bar_base_lines.size(); ++i) {
        const std::vector<float>& b = result.bar_base_lines[i];
        if (b.empty()) continue;
        const int from = (first > 0) ? first : 0;
        const int to   = (last < (int)b.size() - 1) ? last : (int)b.size() - 1;
        for (int k = from; k <= to; ++k) {
            const float value = b[(size_t)k];
            if (!IsValid(value)) continue;
            if (value < low)  low = value;
            if (value > high) high = value;
        }
    }

    // 柱状 / 带 0 轴的指标要把基准值纳入量程
    bool needs_baseline = result.show_zero_line;
    for (indicator_catalog::LineStyle style : result.styles)
        if (style != indicator_catalog::LineStyle::Line) needs_baseline = true;
    if (needs_baseline) {
        if (result.baseline < low)  low = result.baseline;
        if (result.baseline > high) high = result.baseline;
    }
    if (result.from_zero && low > 0.f) low = 0.f;

    if (high - low < 1e-6f) high = low + 1.f;
    // 顶部留白：图例（各线的数值文字）画在子图顶部 rect.top，若柱/线顶端直接顶上去
    // 就会和标签文字叠在一起（成交量柱、多排柱都会中招）。给量程上方留出一截避开标签。
    const float span = high - low;
    if (span > 0.f) high += span * 0.12f;
    vmin = low;
    vmax = high;
}

static void FormatDate(int64_t t, wchar_t* buf, size_t n) {
    if (t > 10000000LL && t < 100000000LL) {          // YYYYMMDD
        int y = (int)(t / 10000);
        int m = (int)((t / 100) % 100);
        int d = (int)(t % 100);
        swprintf_s(buf, n, L"%04d-%02d-%02d", y, m, d);
    } else if (t >= 10000000000LL && t < 1000000000000LL) {  // YYYYMMDDHHMM（分钟线）
        int mo = (int)((t / 1000000) % 100);
        int d  = (int)((t / 10000) % 100);
        int hh = (int)((t / 100) % 100);
        int mi = (int)(t % 100);
        swprintf_s(buf, n, L"%02d-%02d %02d:%02d", mo, d, hh, mi);
    } else {                                           // Unix 秒
        time_t tt = (time_t)t;
        struct tm tmv{};
        localtime_s(&tmv, &tt);
        swprintf_s(buf, n, L"%04d-%02d-%02d", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday);
    }
}

// 副图 Y 轴刻度的数值格式（对齐参考前端 INDICATOR_WINDOWS 的 formatter）
static void FormatAxisValue(indicator_catalog::AxisFormat format, float value,
                            wchar_t* buf, size_t n) {
    switch (format) {
        case indicator_catalog::AxisFormat::Degree:
            swprintf_s(buf, n, L"%.1f°", (double)value);          // 角度
            break;
        case indicator_catalog::AxisFormat::Percent:
            swprintf_s(buf, n, L"%.2f%%", (double)value * 100.0); // 百分比
            break;
        case indicator_catalog::AxisFormat::Volume:
            if (value >= 1e8f)      swprintf_s(buf, n, L"%.1f亿", (double)value / 1e8);
            else if (value >= 1e4f) swprintf_s(buf, n, L"%.0f万", (double)value / 1e4);
            else                    swprintf_s(buf, n, L"%.0f", (double)value);
            break;
        default:
            // 自适应小数位：分钟级 MACD/RSI 等指标量级常在 0.001~0.05，固定两位会全显示成 0.00
            {
                const double av = std::fabs((double)value);
                if (av >= 1.0)          swprintf_s(buf, n, L"%.2f", (double)value);
                else if (av >= 0.01)    swprintf_s(buf, n, L"%.3f", (double)value);
                else if (av >= 0.0001)  swprintf_s(buf, n, L"%.4f", (double)value);
                else                    swprintf_s(buf, n, L"%.5f", (double)value);
            }
            break;
    }
}

// ============================================================
// 工具栏按钮布局（绘制与命中共用，避免状态不同步）
// ============================================================
std::vector<ToolbarButton> ComputeToolbar(AppState& state, float /*w*/) {
    std::vector<ToolbarButton> out;
    const float bw = 60.f, gap = 2.f, pad = 4.f;
    float x = pad;
    for (int i = 0; i < AppState::kPeriodCount; ++i) {
        ToolbarButton b; b.x0 = x; b.x1 = x + bw; b.id = i; b.kind = 0;
        b.label = AppState::kPeriodLabels[i];
#ifdef __APPLE__
        // Mac 当前没有 1 分钟 K 线数据：按钮保留但置灰；补数据后可去掉此分支。
        b.disabled = (i == 0);
#endif
        out.push_back(b); x += bw + gap;
    }
    // 复权按钮组：不复权 / 前复权 / 后复权（与周期按钮同高，置于其右侧）
    x += 8.f;   // 与周期按钮组的间隔
    const bool index_gray = tdx_day::IsIndexCode(state.data_symbol);   // 指数无复权概念 -> 置灰
    for (int i = 0; i < AppState::kAdjustCount; ++i) {
        ToolbarButton b; b.x0 = x; b.x1 = x + bw; b.id = AppState::kAdjustIdBase + i;
        b.kind = 1; b.label = AppState::kAdjustLabels[i]; b.disabled = index_gray;
        out.push_back(b); x += bw + gap;
    }
    return out;
}

// ============================================================
// 参数面板布局（左下角，贴时间轴上方；与键盘精灵右下角错开）
// ============================================================
// ============================================================
// SuperTrend（对齐参考前端 frontend/main.js:2153-2210）
//   1) ST 阶梯虚线：按趋势段着色（多头红 / 空头绿），step:'start'，宽 2，虚线
//   2) 半透明填充带：空头段填 ST↔K线实体上沿（绿 22%），多头段填 ST↔实体下沿（红 22%）
//      —— 前端用 ECharts 堆叠面积实现（基线 + 厚度两 series），这里用逐根矩形等价表达
//   3) 前端主图 Y 轴只由 K 线高低决定（叠加指标不撑大轴），本工程主图量程本就与
//      叠加指标无关，故 ST 超出 K 线范围的部分由主图裁剪自然截断（与前端一致）
// ============================================================
static void DrawSupertrend(AppState& state, const ActiveIndicator& item, const MarketData& md,
                           std::vector<drawcmd::DrawCommand>& commands) {
    const indicator_catalog::Result& result = item.result;
    if (result.lines.empty() || result.dir_series.empty()) return;
    const std::vector<float>& st_line = result.lines[0];
    const std::vector<int>& dir = result.dir_series;
    const size_t count = st_line.size();
    if (count == 0 || dir.size() != count) return;

    const ChartView& view = state.view();
    const int first = view.FirstVisibleIndex();
    const int last  = view.LastVisibleIndex();
    if (last < first) return;

    const plat::Color bull_fill = AppState::Col(248,  81,  73, 0.22f);
    const plat::Color bear_fill = AppState::Col( 63, 185,  80, 0.22f);
    const plat::Color bull_line = AppState::Col(248,  81,  73, 1.f);
    const plat::Color bear_line = AppState::Col( 63, 185,  80, 1.f);
    constexpr float kDash      = 4.f;    // 虚线段长（像素）
    constexpr float kLineWidth = 2.f;

    // ---- 1) 半透明填充带（画在 K 线之下）----
    for (int i = first; i < last && i < (int)count; ++i) {
        const int d = dir[(size_t)i];
        if (d == 0) continue;
        const float st = st_line[(size_t)i];
        if (!IsValid(st)) continue;
        const Bar& bar = md.bars[(size_t)i];
        // 空头：ST 贴价上，填到实体上沿；多头：ST 贴价下，填到实体下沿
        const float edge = (d < 0) ? ((bar.open > bar.close) ? bar.open : bar.close)
                                   : ((bar.open < bar.close) ? bar.open : bar.close);
        const float y_st   = view.PriceToY(st);
        const float y_edge = view.PriceToY(edge);
        const float x0 = view.IndexToX((float)i);
        const float x1 = view.IndexToX((float)(i + 1));
        commands.push_back(MakeFillRect(x0, std::min(y_st, y_edge), x1, std::max(y_st, y_edge),
                                        (d < 0) ? bear_fill : bull_fill, drawcmd::Z_SERIES));
    }

    // ---- 2) ST 阶梯虚线（画在 K 线之上）----
    int prev_dir = dir[(size_t)first];
    for (int i = first; i < last && i < (int)count; ++i) {
        const float st = st_line[(size_t)i];
        if (!IsValid(st)) continue;
        const int d = (dir[(size_t)i] != 0) ? dir[(size_t)i] : prev_dir;
        prev_dir = d;
        const plat::Color line_color = (d < 0) ? bear_line : bull_line;

        const float y_st = view.PriceToY(st);
        const float x0 = view.IndexToX((float)i);
        const float x1 = view.IndexToX((float)(i + 1));
        // 水平段：step:'start' 语义 —— 本根的值保持到下一根
        commands.push_back(MakeDashedLine(x0, y_st, x1, y_st, line_color,
                                          kDash, kLineWidth, drawcmd::Z_OVERLAY));
        // 跳变：竖直连到下一根的值（用下一根的方向色）
        if (i + 1 < (int)count) {
            const float st_next = st_line[(size_t)(i + 1)];
            const int d_next = (dir[(size_t)(i + 1)] != 0) ? dir[(size_t)(i + 1)] : d;
            if (IsValid(st_next)) {
                const float y_next = view.PriceToY(st_next);
                if (y_next != y_st) {
                    const plat::Color next_color = (d_next < 0) ? bear_line : bull_line;
                    commands.push_back(MakeDashedLine(x1, y_st, x1, y_next, next_color,
                                                      kDash, kLineWidth, drawcmd::Z_OVERLAY));
                }
            }
        }
    }
}

// ============================================================
// SAR 抛物转向：主图叠加红/绿小圆圈（对齐通达信）
//   - SAR 在价下（上升段）→ 红色小圆圈；在价上（下降段）→ 绿色小圆圈
//   - 由 result.dir_series 派生逐根 color_index：1=红(涨) / 0=绿(跌)
//   - 仅画圆点（通达信 SAR 即红绿小圆圈），不顺带连线
// ============================================================
static void DrawSar(AppState& state, const ActiveIndicator& item, const MarketData& md,
                    std::vector<drawcmd::DrawCommand>& commands) {
    const indicator_catalog::Result& result = item.result;
    if (result.lines.empty() || result.dot_color_index.empty()) return;
    const std::vector<float>& sar_line = result.lines[0];
    if (sar_line.size() != result.dot_color_index.size()) return;

    const plat::Color up_color   = AppState::Col(248,  81,  73, 1.f);  // 红：多头（SAR 在价下）
    const plat::Color down_color = AppState::Col( 63, 185,  80, 1.f);  // 绿：空头（SAR 在价上）
    constexpr float kDotRadius = 2.8f;
    commands.push_back(MakeDot(0, sar_line, &result.dot_color_index,
                               up_color, down_color, kDotRadius, drawcmd::Z_OVERLAY));
}

// ============================================================
// 参数面板布局：把 schema 里的"逻辑参数"展平成"行"
//   Int / Float / Bool / Enum  -> 1 行
//   PeriodList                 -> N 行（每项一行）
// 条件显示不满足的逻辑参数不产生行（对齐前端 onMaTypeChange 联动）
// 行的语义由 state.param_row_bindings 记录（参数索引 + 列表项索引 + 类型）
// ============================================================

// ---- 参数行标签文本（如 "快线:" / "均线 1:"）----
static std::wstring ParamRowLabel(const indicator_catalog::ParamSpec& spec, int item_index) {
    std::wstring label = spec.name;
    if (spec.type == indicator_catalog::ParamType::PeriodList)
        label += L" " + std::to_wstring(item_index + 1);
    label += L":";
    return label;
}

// ---- 参数数值的显示文本 ----
// 按量级选小数位，小数不能被截成 0（beta=0.0005 曾显示成 "0.00"，看着像被清零）：
//   |v| >= 1 -> 整数直接印整数，否则 2 位
//   0.1~1 -> 3 位；0.01~0.1 -> 4 位；0.001~0.01 -> 5 位；更小 -> 6 位
// 末尾多余的 0 去掉（0.0500 -> 0.05）
static std::wstring FormatParamNumber(float v) {
    wchar_t buf[32];
    if (std::fabs(v - std::round(v)) < 1e-6f && std::fabs(v) < 1e9f) {
        swprintf_s(buf, L"%d", (int)std::lround(v));
        return buf;
    }
    const float a = std::fabs(v);
    int decimals = 2;
    if      (a < 0.001f) decimals = 6;
    else if (a < 0.01f)  decimals = 5;
    else if (a < 0.1f)   decimals = 4;
    else if (a < 1.f)    decimals = 3;
    swprintf_s(buf, L"%.*f", decimals, (double)v);

    std::wstring text = buf;
    if (text.find(L'.') != std::wstring::npos) {
        while (!text.empty() && text.back() == L'0') text.pop_back();
        if (!text.empty() && text.back() == L'.') text.pop_back();
    }
    return text;
}

// ---- 参数行输入框内显示的文本（布局测宽与绘制共用同一份逻辑）----
static std::wstring ParamRowValueText(const indicator_catalog::ParamSpec& spec,
                                      const indicator_catalog::ParamSlot& slot,
                                      int item_index,
                                      const std::wstring* edit_text) {
    if (edit_text != nullptr) return *edit_text + L"|";    // 编辑中：键入内容 + 光标
    if (spec.type == indicator_catalog::ParamType::Enum) return slot.text;
    if (spec.type == indicator_catalog::ParamType::PeriodList)
        return std::to_wstring(slot.list[(size_t)item_index]);
    return FormatParamNumber(slot.num);
}

// ---- UTF-8（窄）-> 宽字符，用于显示指标列名 ----
static std::wstring Utf8ToWide(const std::string& text) { return plat::Utf8ToWide(text); }

// ---- 图例里的数值文本：无效值（NaN）显示 "--"，避免印出 nan ----
static std::wstring FormatLegendValue(indicator_catalog::AxisFormat format, float value) {
    if (!IsValid(value)) return L"--";
    wchar_t buffer[32];
    FormatAxisValue(format, value, buffer, 32);
    return buffer;
}

// ---- 文本像素宽度估算：Consolas 12pt（96dpi 字号 16px）
//      拉丁字符约 9px，CJK 全角约 16px（DirectWrite 中文回退为全角）----
static float EstimateTextWidth(const std::wstring& text) {
    float width = 0.f;
    for (wchar_t ch : text) {
        const unsigned code = (unsigned)ch;
        width += (code >= 0x2E80) ? 16.f : 9.f;
    }
    return width;
}

// ============================================================
// 主图叠加指标顶部图例：跟随十字光标显示当前 K 线各叠加指标的实时数值
//   - 对齐通达信：主图左上角随光标更新显示 MA / SAR / SUPERTREND 等当前值
//   - SAR 文本按逐根方向着色（红=价下多头 / 绿=价上空头），其余按各自线色
//   - 无十字光标时显示最右一根（最后可见）的数值，保持信息常驻
// ============================================================
static void DrawMainOverlayLegend(AppState& state,
                                 std::vector<drawcmd::DrawCommand>& commands,
                                 std::deque<std::wstring>& text_pool) {
    const ChartView& view = state.view();
    const int last  = view.LastVisibleIndex();
    const int probe = view.HasCrosshair() ? view.CrossIndex() : last;
    if (probe < 0) return;

    float legend_x = 4.f;
    const float legend_right = (float)state.view().PlotRight() - 6.f;
    const float top_y = state.main_pane.top + 1.f;

    for (const ActiveIndicator& ov : state.overlays) {
        const indicator_catalog::Result& result = ov.result;

        if (result.style_kind == indicator_catalog::StyleKind::Sar) {
            // SAR：单行，文本按逐根方向着色（红=涨/价下，绿=跌/价上）
            if (result.lines.empty() || result.lines[0].empty()) continue;
            const std::vector<float>& sar_line = result.lines[0];
            int idx = probe; if (idx >= (int)sar_line.size()) idx = (int)sar_line.size() - 1;
            if (idx < 0) idx = 0;
            const float v = sar_line[(size_t)idx];
            std::wstring entry = L"SAR:";
            entry += FormatLegendValue(result.axis_format, v);
            plat::Color col = AppState::kText;
            if ((size_t)idx < result.dot_color_index.size())
                col = result.dot_color_index[(size_t)idx] ? AppState::Col(248, 81, 73, 1.f)
                                                          : AppState::Col(63, 185, 80, 1.f);
            const float entry_w = EstimateTextWidth(entry);
            if (legend_x + entry_w > legend_right) break;
            text_pool.push_back(entry);
            commands.push_back(MakeText(legend_x, top_y, text_pool.back().c_str(), col, drawcmd::Z_OVERLAY));
            legend_x += entry_w + 10.f;
            continue;
        }

        // 其余主图叠加（MA / Supertrend / 通用 Line）：逐行显示数值
        for (size_t line = 0; line < result.lines.size(); ++line) {
            const std::vector<float>& values = result.lines[line];
            if (values.empty()) continue;
            int idx = probe; if (idx >= (int)values.size()) idx = (int)values.size() - 1;
            if (idx < 0) idx = 0;
            std::wstring name = (line < result.column_names.size())
                                   ? Utf8ToWide(result.column_names[line]) : result.title;
            if (name.empty()) name = L"L" + std::to_wstring(line + 1);
            std::wstring entry = name + L":";
            entry += FormatLegendValue(result.axis_format, values[(size_t)idx]);
            const float entry_w = EstimateTextWidth(entry);
            if (legend_x + entry_w > legend_right) break;
            text_pool.push_back(entry);
            const plat::Color col = (line < result.colors.size()) ? result.colors[line] : AppState::kText;
            commands.push_back(MakeText(legend_x, top_y, text_pool.back().c_str(), col, drawcmd::Z_OVERLAY));
            legend_x += entry_w + 10.f;
        }
    }
}

// ---- 键盘精灵（命令面板）矩形：绘制与"参数面板避让"共用 ----
struct PaletteRect { float x0 = 0.f, y0 = 0.f, x1 = 0.f, y1 = 0.f; };

static PaletteRect ComputePaletteRect(const AppState& state) {
    const float row_h    = 20.f;
    const int   max_rows = 8;
    const int   row_count = std::min((int)state.palette_matches.size(), max_rows);
    const float panel_w = 320.f;
    const float panel_h = row_h * (float)(row_count + 1) + 8.f;

    PaletteRect r;
    r.x0 = (float)state.client_w - panel_w - 8.f;
    r.x1 = r.x0 + panel_w;
    // 锚定主图底部（而非屏幕底部）：屏幕底部是最后一个子图（公式/VOL 等），
    // 旧逻辑把键盘精灵面板压在子图上，会遮住整个子图（表现为"公式没柱子/渲染不出来"）
    r.y1 = state.main_pane.bottom - 6.f;
    r.y0 = r.y1 - panel_h;
    return r;
}

ParamPanelLayout ComputeParamPanel(AppState& state) {
    ParamPanelLayout L;
    if (state.param_panel_catalog < 0) return L;

    const int catalog = state.param_panel_catalog;
    const std::vector<indicator_catalog::ParamSpec>& schema = indicator_catalog::ParamSchema(catalog);
    const indicator_catalog::ParamSet& set = state.indicator_params[(size_t)catalog];
    const float h = (float)state.client_h;

    // ---- 展平：逻辑参数 -> 行 ----
    state.param_row_bindings.clear();
    for (size_t i = 0; i < schema.size() && i < set.slots.size(); ++i) {
        if (!indicator_catalog::ParamVisible(catalog, set, i)) continue;
        const indicator_catalog::ParamSpec& spec = schema[i];
        if (spec.type == indicator_catalog::ParamType::PeriodList) {
            const std::vector<int>& list = set.slots[i].list;
            for (size_t k = 0; k < list.size(); ++k) {
                AppState::ParamRowBinding binding;
                binding.param_index = (int)i;
                binding.item_index  = (int)k;
                binding.kind        = (int)spec.type;
                state.param_row_bindings.push_back(binding);
            }
        } else {
            AppState::ParamRowBinding binding;
            binding.param_index = (int)i;
            binding.item_index  = 0;
            binding.kind        = (int)spec.type;
            state.param_row_bindings.push_back(binding);
        }
    }
    const size_t row_count = state.param_row_bindings.size();

    // ---- 每行的"删除 / 追加"按钮（决定面板右侧内容边界）----
    std::vector<char> row_has_del(row_count, 0);
    std::vector<char> row_has_add(row_count, 0);
    bool any_del = false;
    bool any_add = false;
    for (size_t i = 0; i < row_count; ++i) {
        const AppState::ParamRowBinding& binding = state.param_row_bindings[i];
        const indicator_catalog::ParamSpec& spec = schema[(size_t)binding.param_index];
        if (spec.type != indicator_catalog::ParamType::PeriodList) continue;
        const std::vector<int>& list = set.slots[(size_t)binding.param_index].list;
        if (list.size() > 1) { row_has_del[i] = 1; any_del = true; }
        if ((size_t)binding.item_index + 1 == list.size() && spec.list_max > 0) {
            row_has_add[i] = 1;
            any_add = true;
        }
    }

    // ---- 标签列 / 值列宽度 ----
    // 输入框统一排在标签列右侧（所有行对齐到同一列），保证不会压住"均线类型""ATR归一化"这类长名字
    float max_label_w = 0.f;
    float max_value_w = 0.f;
    for (size_t i = 0; i < row_count; ++i) {
        const AppState::ParamRowBinding& binding = state.param_row_bindings[i];
        const indicator_catalog::ParamSpec& spec = schema[(size_t)binding.param_index];
        const indicator_catalog::ParamSlot& slot = set.slots[(size_t)binding.param_index];

        max_label_w = std::max(max_label_w,
                               EstimateTextWidth(ParamRowLabel(spec, binding.item_index)));
        if (spec.type == indicator_catalog::ParamType::Bool) continue;

        std::wstring edit_buf;
        const std::wstring* edit = nullptr;
        if (state.param_edit_row == (int)i && state.param_edit_catalog == catalog) {
            edit_buf = state.param_edit_text;
            edit = &edit_buf;
        }
        max_value_w = std::max(max_value_w,
                               EstimateTextWidth(ParamRowValueText(spec, slot, binding.item_index, edit)));
    }

    // ---- 横向布局（相对面板左边缘）----
    const float label_x      = 4.f;
    const float label_gap    = 10.f;
    const float input_x0     = label_x + max_label_w + label_gap;
    const float input_w      = std::max(56.f, max_value_w + 10.f);
    const float input_x1     = input_x0 + input_w;
    const float btn_minus_x0 = input_x1 + 6.f;
    const float btn_plus_x0  = btn_minus_x0 + 18.f;
    const float del_x0       = btn_plus_x0 + 20.f;
    const float add_x0       = del_x0 + 18.f;

    // 面板右边界 = 最右侧控件（追加 > 删除 > +/-）
    float pw = 0.f;
    if (row_count > 0) {
        float content_right = btn_plus_x0 + 16.f;
        if (any_del) content_right = std::max(content_right, del_x0 + 14.f);
        if (any_add) content_right = std::max(content_right, add_x0 + 26.f);
        pw = content_right + 6.f;
    } else {
        pw = 150.f;                                   // 无参数：只放标题与"无参数"提示
    }

    const float title_h = 20.f;
    const float row_h   = 22.f;
    const float pad     = 6.f;
    const float ph      = title_h + pad
                        + ((row_count > 0) ? (float)row_count * row_h : 20.f)
                        + pad;

    // ---- 标题：过长则截断（否则会被右上角关闭按钮压住）----
    std::wstring title = L"参数: " +
        indicator_catalog::ParamTitle(catalog, state.indicator_params[(size_t)catalog]);
    const float title_avail = pw - label_x - 18.f - 6.f;   // 左边距 + 关闭按钮 + 间隙
    if (EstimateTextWidth(title) > title_avail) {
        size_t keep = title.size();
        while (keep > 0 && EstimateTextWidth(title.substr(0, keep) + L"…") > title_avail) --keep;
        title = title.substr(0, keep) + L"…";
    }
    L.title = title;

    // 位置：默认贴**左下角**（原来靠右，会压住右侧筹码面板的底部统计信息）；
    // 键盘精灵打开时若横向有重叠才上移避让；用户拖动过后用其位置。
    float px = 8.f;
    // 锚定主图底部（而非屏幕底部）：屏幕底部是最后一个子图（公式/VOL 等），
    // 旧逻辑把参数面板压在子图上，会遮住整个子图（表现为"公式没柱子/渲染不出来"）
    float py = state.main_pane.bottom - 6.f - ph;
    if (py < AppState::kTopBand) py = AppState::kTopBand;
    if (state.palette_active) {
        const PaletteRect palette = ComputePaletteRect(state);
        if (px + pw > palette.x0) {            // 仅横向重叠才需要避让（面板在左下、精灵在右下，通常不重叠）
            py = palette.y0 - 6.f - ph;
            if (py < AppState::kTopBand) py = AppState::kTopBand;
        }
    }
    if (state.param_panel_moved) {
        px = state.param_panel_x;
        py = state.param_panel_y;
        const float max_x = (float)state.client_w - pw;
        float max_y = state.main_pane.bottom - ph;   // 不允许拖到主图下方的子图上
        if (max_y < AppState::kTopBand) max_y = AppState::kTopBand;
        if (px < 0.f) px = 0.f;
        if (max_x >= 0.f && px > max_x) px = max_x;
        if (py < AppState::kTopBand) py = AppState::kTopBand;
        if (max_y >= AppState::kTopBand && py > max_y) py = max_y;
    }

    L.x0 = px;
    L.x1 = px + pw;
    L.y0 = py;
    L.y1 = py + ph;
    L.close_x0 = L.x1 - 18.f;  L.close_y0 = L.y0 + 2.f;
    L.close_x1 = L.x1 - 4.f;   L.close_y1 = L.close_y0 + 16.f;
    // 标题栏当作拖动把手（避开右上角的关闭按钮）
    L.title_x0 = L.x0;               L.title_y0 = L.y0;
    L.title_x1 = L.close_x0 - 2.f;   L.title_y1 = L.y0 + title_h;

    // ---- 每行的控件 ----
    const float input_x0_abs = L.x0 + input_x0;
    const float input_x1_abs = L.x0 + input_x1;
    const float btn_minus_abs = L.x0 + btn_minus_x0;
    const float btn_plus_abs  = L.x0 + btn_plus_x0;
    const float del_abs       = L.x0 + del_x0;
    const float add_abs       = L.x0 + add_x0;

    float y = L.y0 + title_h + pad;
    for (size_t i = 0; i < row_count; ++i) {
        const AppState::ParamRowBinding& binding = state.param_row_bindings[i];

        ParamRowRects r;
        r.input_x0 = input_x0_abs;  r.input_x1 = input_x1_abs;
        r.input_y0 = y + 1.f;        r.input_y1 = y + 19.f;

        // [−][+]：数值型是增减，枚举型是上一个/下一个候选
        L.buttons.push_back(ParamButton{ (int)i, btn_minus_abs, btn_minus_abs + 16.f, y + 2.f, y + 18.f, 0 });
        L.buttons.push_back(ParamButton{ (int)i, btn_plus_abs,  btn_plus_abs  + 16.f, y + 2.f, y + 18.f, 1 });

        if (row_has_del[i]) {
            r.has_del = true;
            r.del_x0 = del_abs;  r.del_x1 = del_abs + 14.f;
            r.del_y0 = y + 2.f;   r.del_y1 = y + 18.f;
        }
        if (row_has_add[i]) {
            r.has_add = true;
            r.add_x0 = add_abs;  r.add_x1 = add_abs + 26.f;
            r.add_y0 = y + 2.f;   r.add_y1 = y + 18.f;
        }
        L.rows.push_back(r);        // 必须最后压栈：has_del/has_add 在上面才被填好
        y += row_h;
    }

    L.visible = true;
    return L;
}

// ============================================================
// 命中测试：判断点击位置落在哪个指标上（供指标右键菜单使用）
//   * 主图：按像素距离命中最近的叠加指标线（阈值 kHitPx）；
//           未命中任何线返回 -1 —— 避免在 K 线上右键误弹叠加指标菜单
//   * 副图：副图整块都属于该窗口的指标，点中线按距离取最近的一条，
//           没点中线也返回该副图的指标（与通达信一致：右键点窗口 = 操作该窗口的指标）
// ============================================================
int HitTestIndicator(AppState& state, float x, float y) {
    if (y < AppState::kTopBand) return -1;                 // 工具栏区域不参与

    const ChartView& view = state.view();
    const int index = (int)std::lround(view.XToIndex(x));
    if (index < 0) return -1;
    if (!state.LockMarketData()) return -1;

    constexpr float kHitPx = 8.f;               // 命中阈值（像素）：仍需点到线上，仅允许小幅误差
    float best_dist = 1e30f;
    int   best_catalog = -1;

    // ---- 主图：遍历所有叠加指标组，取最近的一条线 ----
    if (y >= state.main_pane.top && y <= state.main_pane.bottom) {
        for (const ActiveIndicator& ov : state.overlays) {
            if (ov.catalog < 0) continue;
            for (const std::vector<float>& line : ov.result.lines) {
                if (index >= (int)line.size()) continue;
                const float v = line[(size_t)index];
                if (!IsValid(v)) continue;
                const float d = std::fabs(view.PriceToY(v) - y);
                if (d <= kHitPx && d < best_dist) { best_dist = d; best_catalog = ov.catalog; }
            }
        }
    }

    // ---- 子图：各 pane 有自己的数值映射 ----
    for (size_t s = 0; s < state.sub_panes.size(); ++s) {
        if (y < state.sub_rects[s].top || y > state.sub_rects[s].bottom) continue;
        const ActiveIndicator& item = state.sub_panes[s];
        if (item.catalog < 0) continue;
        if (state.pane_maps.size() <= s + 1) continue;
        const drawcmd::PaneMapping& mapping = state.pane_maps[s + 1];
        for (const std::vector<float>& line : item.result.lines) {
            if (index >= (int)line.size()) continue;
            const float v = line[(size_t)index];
            if (!IsValid(v)) continue;
            const float d = std::fabs(mapping.ValueToY(v) - y);
            if (d <= kHitPx && d < best_dist) { best_dist = d; best_catalog = item.catalog; }
        }
        // 副图整块都是这一个指标的：没点中线也命中该副图的指标
        // （对齐通达信"右键指标窗口 = 操作该窗口的指标"；
        //   主图仍要求点中具体某条线，避免在 K 线上右键误弹叠加指标菜单）
        if (best_catalog < 0) best_catalog = item.catalog;
    }

    // ---- 用户公式（DSL）：每条公式各自独立命中（主图叠加要求点中线；子图整块命中）----
    {
        int slot = (int)state.sub_panes.size();   // 非主图公式的子图槽从 regular_sub 起
        for (size_t fi = 0; fi < state.formulas.size(); ++fi) {
            const formula_host::FormulaState& fstate = state.formulas[fi];
            if (!fstate.enabled) continue;
            if (!fstate.placement_main) {
                if ((size_t)slot < state.sub_rects.size()) {
                    const PaneRect& r = state.sub_rects[(size_t)slot];
                    if (y >= r.top && y <= r.bottom) {
                        state.context_formula_index = (int)fi;
                        return AppState::kHitFormula;
                    }
                }
                ++slot;   // 推进槽计数（与 BuildFrame 的分配次序一致）
            } else if (y >= state.main_pane.top && y <= state.main_pane.bottom) {
                for (const std::vector<float>& line : fstate.result.lines) {
                    if (index >= (int)line.size()) continue;
                    const float v = line[(size_t)index];
                    if (!IsValid(v)) continue;
                    const float d = std::fabs(view.PriceToY(v) - y);
                    if (d <= kHitPx && d < best_dist) {
                        best_dist = d; best_catalog = AppState::kHitFormula;
                        state.context_formula_index = (int)fi;
                    }
                }
            }
        }
    }

    // 必须点中指标线本身才返回指标（点 K 线或 pane 空白处不弹右键菜单）
    return best_catalog;
}

// ============================================================
// 构建一帧的绘图命令流
// ============================================================

// 筹码分布（CYQ）：在主图右侧竖直面板画成本分布条。
// 分布条 Y 对齐主图价格轴（pane_maps[0].ValueToY），与 K 线同一价格尺度（正确性关键）。
static void DrawCostDistribution(AppState& state, const MarketData& md,
                                 std::vector<drawcmd::DrawCommand>& commands,
                                 std::deque<std::wstring>& text_pool) {
    const cost_distribution::CostResult& cr = state.cost.cache;
    const float w = (float)state.client_w;
    const float main_top = state.main_pane.top;
    const float main_bottom = state.main_pane.bottom;

    const float chip_x0 = state.view().PlotRight();       // 面板左界（= 主图绘图区右界，随筹码开关自适应）
    const float chip_x1 = w - AppState::kAxisRight;       // 面板右界（= 价轴左缘）
    const float panel_w = chip_x1 - chip_x0;

    // 面板高度**高于 K 线窗格**（与通达信一致）：一直延伸到图表底部，
    // 主图下方多出来的那块空白用来放统计信息，这样统计文字完全不遮挡筹码条。
    const float chart_bottom = (float)state.client_h - AppState::kAxisBottom;
    const float panel_bottom = (chart_bottom > main_bottom) ? chart_bottom : main_bottom;

    // 裁剪到面板区域：分布条/线条按主图价格轴映射，超出主图可见价格范围的部分裁掉（与 K 线一致）
    commands.push_back(MakeClip(chip_x0, main_top, chip_x1, panel_bottom));

    // 面板背景（整块，含下方放统计信息的空白区）
    commands.push_back(MakeFillRect(chip_x0, main_top, chip_x1, panel_bottom,
                                   AppState::kPanel, drawcmd::Z_OVERLAY));

    const drawcmd::PaneMapping& main_map = state.pane_maps[0];

    // 行高按"相邻行价格的像素间距"算，不能用 main_h/rows：
    // 缩放到近端价格区间时价格间距远大于 main_h/rows，用固定高度会让条与条之间留缝（视觉上又空又稀）。
    // 且 row_price 并非严格等距（每行聚合的桶数不完全相同），因此上下边界取与相邻行的中点，
    // 再各外扩 0.35px 抗锯齿，保证逐行严丝合缝。
    const int rows = cr.rows;
    const float price_step = (rows > 1) ? (cr.row_price[1] - cr.row_price[0]) : 0.f;

    for (int k = 0; k < rows; ++k) {
        const float price = cr.row_price[(size_t)k];
        float p_top, p_bot;
        if (rows > 1) {
            p_top = (k + 1 < rows) ? (price + cr.row_price[(size_t)k + 1]) * 0.5f
                                   : price + (price - cr.row_price[(size_t)k - 1]) * 0.5f;
            p_bot = (k - 1 >= 0)    ? (price + cr.row_price[(size_t)k - 1]) * 0.5f
                                   : price - (cr.row_price[(size_t)k + 1] - price) * 0.5f;
        } else {
            p_top = price + 0.5f * price_step;
            p_bot = price - 0.5f * price_step;
        }
        float ya = main_map.ValueToY(p_top);
        float yb = main_map.ValueToY(p_bot);
        if (ya > yb) { const float t = ya; ya = yb; yb = t; }
        ya -= 0.35f;
        yb += 0.35f;
        if (yb - ya < 1.f) yb = ya + 1.f;      // 极端缩放下至少 1px，避免整行消失
        const float bar_len = (cr.peak > 0.0)
                                  ? (float)(cr.row_dist[(size_t)k] / cr.peak * panel_w)
                                  : 0.f;
        if (bar_len <= 0.3f) continue;         // 该价位确实没有筹码
        commands.push_back(MakeFillRect(chip_x0, ya, chip_x0 + bar_len, yb,
                                       AppState::kCyan, drawcmd::Z_OVERLAY));
    }

    // 截止日收盘价（金色虚线）+ 平均成本线（金色实线），贯穿面板
    // 注意：原来是 md.bars.back().close（永远是最后一根），截止日已随光标变，必须用 as_of_close。
    if (cr.as_of_close > 0.f) {
        const float y_now = main_map.ValueToY(cr.as_of_close);
        commands.push_back(MakeDashedLine(chip_x0, y_now, chip_x1, y_now,
                                         AppState::kGold, 4.f, 1.f, drawcmd::Z_OVERLAY));
    }
    const float y_avg = main_map.ValueToY(cr.avg_cost);
    commands.push_back(MakeLineSeg(chip_x0, y_avg, chip_x1, y_avg, AppState::kGold, drawcmd::Z_OVERLAY));

    // ---- 统计信息：放在面板**底部**（通达信同样把统计放在筹码面板下方）----
    // 主图下方的空白区不放任何筹码条，所以这里用普通文字、不需要不透明底块，
    // 彻底避免"文字把筹码峰盖住"。
    {
        std::wstring date_str;
        if (cr.as_of >= 0 && (size_t)cr.as_of < md.frame.date.size()) {
            for (char c : md.frame.date[(size_t)cr.as_of]) date_str += (wchar_t)(unsigned char)c;
        }
        wchar_t l1[64], l2[40], l3[64], l4[40], l5[40], l6[40], l7[40];
        // 获利比例：与通达信一致，跟随**十字光标所在价格**（无光标时用截止日收盘价）。
        // 光标纵向移动不会触发重建，这里按需实时算（WinnerAt = 对桶分布做一次前缀和）。
        float win_price = cr.as_of_close;
        if (state.view().HasCrosshair()) {
            const float cross_y = state.view().CrossY();
            const drawcmd::PaneMapping& mm = state.pane_maps[0];
            if (cross_y >= mm.top && cross_y <= mm.bottom) win_price = state.view().CrossPrice();
        }
        if (!(win_price > 0.f)) win_price = cr.as_of_close;
        const float winner_ratio = state.cost.impl.WinnerAt(win_price);

        swprintf_s(l1, L"筹码 %ls", date_str.c_str());
        swprintf_s(l2, L"均成 %.2f", cr.avg_cost);
        swprintf_s(l3, L"获利 %.1f%% @%.2f", winner_ratio * 100.f, win_price);
        swprintf_s(l4, L"90%% %.2f~%.2f", cr.cost5, cr.cost95);
        swprintf_s(l5, L"集中 %.1f%%", cr.concentration90 * 100.f);
        swprintf_s(l6, L"70%% %.2f~%.2f", cr.cost15, cr.cost85);
        swprintf_s(l7, L"集中 %.1f%%", cr.concentration70 * 100.f);
        const wchar_t* lines[7] = { l1, l2, l3, l4, l5, l6, l7 };
        if (std::getenv("KLINE_DUMP_CHIP_TEXT") != nullptr) {
            for (int i = 0; i < 7; ++i) {
                printf("[chip-text] L%d = '%s'\n", i + 1, plat::WideToUtf8(lines[i]).c_str());
            }
        }

        const float line_h = 14.f;
        const float block_h = 7.f * line_h;
        float info_y = main_bottom + 6.f;                    // 紧贴筹码条下沿（通达信同样把统计放在筹码下方）
        // 空间不足（例如没有副图、面板与主图等高）时退化为贴面板底部
        if (info_y + block_h > panel_bottom - 2.f)
            info_y = panel_bottom - block_h - 2.f;
        for (int i = 0; i < 7; ++i) {
            text_pool.emplace_back(lines[i]);
            commands.push_back(MakeText(chip_x0 + 4.f, info_y, text_pool.back().c_str(),
                                       (i == 0) ? AppState::kGold : AppState::kText,
                                       drawcmd::Z_CURSOR));
            info_y += line_h;
        }
    }

    commands.push_back(MakeClipPop());
}

// 用户公式（DSL）渲染辅助函数前向声明（函数体定义在文件下方，BuildFrame 内调用）
static void DrawFormulaOverlay(AppState& state, const formula_host::FormulaState& fstate,
                               std::vector<drawcmd::DrawCommand>& commands,
                               std::deque<std::wstring>& text_pool);
static void DrawFormulaSubPane(AppState& state,
                                std::vector<drawcmd::DrawCommand>& commands,
                                std::deque<std::wstring>& text_pool,
                                int pane, const PaneRect& rect,
                                const formula_host::FormulaState& fstate, float draw_w);

static void BuildFrame(AppState& state, const MarketData& md,
                       std::vector<drawcmd::DrawCommand>& commands,
                       std::deque<std::wstring>& text_pool,
                       std::vector<std::vector<uint8_t>>* mask_scratch,
                       std::vector<std::vector<float>>*   float_scratch) {
    const float w = (float)state.client_w;
    const float h = (float)state.client_h;
    ChartView& view = state.view();

    // 防御性：保证 state.sub_rects / state.main_pane 与当前面板组成（含用户公式子图）
    // 一致。否则运行时应用公式后旧矩形未重算，公式线会画到成交量等已有子图上。
    indicator_manager::LayoutPanes(state, (int)w, (int)h);

    // 绘图区右界：开筹码时=含筹码面板左缘，关筹码时=价格轴左缘（随窗口宽与开关自适应）
    const float plot_right = view.PlotRight();

    commands.push_back(MakeFillRect(0, 0, w, h, AppState::kBg, drawcmd::Z_BACKGROUND));

    // ---- 顶部工具栏（周期切换 + 复权切换）----
    commands.push_back(MakeFillRect(0, 0, w, AppState::kTopBand, AppState::kToolbar, drawcmd::Z_BACKGROUND));
    float toolbar_right = AppState::kTopBand;   // 工具栏按钮组右界（避免遮挡下方日期文本）
    {
        const auto tbtns = ComputeToolbar(state, w);
        for (const auto& b : tbtns) {
            toolbar_right = std::max(toolbar_right, b.x1);
            bool selected;
            plat::Color bg, tx;
            if (b.kind == 1) {                 // 复权按钮
                selected = ((b.id - AppState::kAdjustIdBase) == state.adjust_mode) && !b.disabled;
                bg = selected ? AppState::kPanelSel : AppState::kPanel;
                tx = selected ? AppState::kGold    : AppState::kText;
            } else {                            // 周期按钮
                selected = (b.id == state.period);
                bg = selected ? AppState::kPanelSel : AppState::kPanel;
                tx = selected ? AppState::kGold    : AppState::kText;
            }
            if (b.disabled) { bg = AppState::kToolbar; tx = AppState::kGrid; }   // 置灰（指数）
            commands.push_back(MakeFillRect(b.x0, 4.f, b.x1, AppState::kTopBand - 4.f, bg, drawcmd::Z_CURSOR));
            const float label_w = (float)wcslen(b.label) * 12.f;
            text_pool.push_back(b.label);
            commands.push_back(MakeText(b.x0 + (b.x1 - b.x0 - label_w) * 0.5f,
                                       AppState::kTopBand * 0.5f - 6.f,
                                       text_pool.back().c_str(), tx, drawcmd::Z_CURSOR));
        }
    }
    commands.push_back(MakeLineSeg(0, AppState::kTopBand, w, AppState::kTopBand, AppState::kGrid, drawcmd::Z_BACKGROUND));

    const int first = view.FirstVisibleIndex();
    const int last  = view.LastVisibleIndex();
    if (last < first) return;

    const float bar_w  = view.BarWidth();
    const float draw_w = (bar_w - 1.f > 1.f) ? bar_w - 1.f : 1.f;
    const int   regular_sub = (int)state.sub_panes.size();
    // 用户公式：每条「非主图叠加」公式各占一个独立子图位（任务 #80）
    int   formula_sub = 0;
    for (const auto& f : state.formulas)
        if (f.enabled && !f.placement_main) ++formula_sub;
    const int   sub_count = regular_sub + formula_sub + backtest_panes::ExtraPaneCount(state);
    constexpr float kGridDash = 4.f;        // 网格虚线节距（像素）

    // ---- pane 映射 ----
    state.pane_maps.assign((size_t)sub_count + 1, drawcmd::PaneMapping{});

    state.pane_maps[0].x_origin    = view.IndexToX(0.f);
    state.pane_maps[0].bar_spacing = bar_w;
    state.pane_maps[0].top         = state.main_pane.top;
    state.pane_maps[0].bottom      = state.main_pane.bottom;
    state.pane_maps[0].vmin        = view.PriceMin();
    state.pane_maps[0].vmax        = view.PriceMax();
    state.pane_maps[0].view        = &view;

    for (int s = 0; s < regular_sub; ++s) {
        float vmin = 0.f;
        float vmax = 1.f;
        ComputeRange(state.sub_panes[(size_t)s].result, first, last, vmin, vmax);

        drawcmd::PaneMapping& mapping = state.pane_maps[(size_t)s + 1];
        mapping.x_origin    = view.IndexToX(0.f);
        mapping.bar_spacing = bar_w;
        mapping.top         = state.sub_rects[(size_t)s].top;
        mapping.bottom      = state.sub_rects[(size_t)s].bottom;
        mapping.vmin        = vmin;
        mapping.vmax        = vmax;
    }

    // 用户公式（子图位）：每条非主图公式各占一个独立子图位，与指标子图同构。
    // 顺序：按 state.formulas 中「非主图且启用」的出现次序，紧接 regular_sub 之后连续分配。
    {
        int slot = regular_sub;
        for (auto& fstate : state.formulas) {
            if (!(fstate.enabled && !fstate.placement_main)) continue;
            float vmin = 0.f, vmax = 1.f;
            ComputeRange(fstate.result, first, last, vmin, vmax);

            // 价格类公式（如 MA/EMA of CLOSE）共享主图价格轴：否则平滑的 MA 被
            // 子图自身量程拉伸放大，肉眼会误判成更敏感的短周期均线（如 MA5）。
            // 判定：公式全量值域落在主图价格轴 [0.5×, 1.5×] 区间内且为正。
            const float price_lo = state.pane_maps[0].vmin;
            const float price_hi = state.pane_maps[0].vmax;
            const float price_mid = 0.5f * (price_lo + price_hi);
            float fmin = 1e30f, fmax = -1e30f;
            for (const std::vector<float>& line : fstate.result.lines) {
                for (float v : line) {
                    if (!IsValid(v)) continue;
                    if (v < fmin) fmin = v;
                    if (v > fmax) fmax = v;
                }
            }
            const bool price_like = (price_mid > 0.f) && IsValid(fmin) && IsValid(fmax) &&
                                    (fmin >= price_lo * 0.5f) && (fmax <= price_hi * 1.5f);
            if (price_like) { vmin = price_lo; vmax = price_hi; }

            drawcmd::PaneMapping& mapping = state.pane_maps[(size_t)slot + 1];
            mapping.x_origin    = view.IndexToX(0.f);
            mapping.bar_spacing = bar_w;
            mapping.top         = state.sub_rects[(size_t)slot].top;
            mapping.bottom      = state.sub_rects[(size_t)slot].bottom;
            mapping.vmin        = vmin;
            mapping.vmax        = vmax;
            // 子图不得挂 view：否则 ValueToY 走 view->PriceToY（主图股价映射），
            // 会把指标值当成股价映射到屏幕外，柱/线全部消失。必须用 vmin/vmax 映射。
            ++slot;
        }
    }

    // 回测两槽（净值/回撤）：填基础几何 + 自动量程（模块化：由 BacktestPanes 负责）
    {
        const int nav_slot = state.backtest_nav_slot;
        const int dd_slot  = state.backtest_dd_slot;
        if (nav_slot >= 0 && dd_slot >= 0) {
            for (int s : {nav_slot, dd_slot}) {
                drawcmd::PaneMapping& mapping = state.pane_maps[(size_t)s + 1];
                mapping.x_origin    = view.IndexToX(0.f);
                mapping.bar_spacing = bar_w;
                mapping.top         = state.sub_rects[(size_t)s].top;
                mapping.bottom      = state.sub_rects[(size_t)s].bottom;
            }
            backtest_panes::FillMappings(state, first, last);
        }
    }

    // 副图手动垂直量程（任务 #83）：用户拖拽副图价格轴后覆盖自动量程
    for (int i = 0; i < sub_count; ++i) {
        if ((size_t)i < state.sub_zoomed.size() && state.sub_zoomed[(size_t)i]) {
            drawcmd::PaneMapping& m = state.pane_maps[(size_t)i + 1];
            m.vmin = state.sub_zoom_min[(size_t)i];
            m.vmax = state.sub_zoom_max[(size_t)i];
        }
    }

    // ---- 主图网格（水平虚线）+ 右侧价格刻度 ----
    // 条数随窗口高度动态变化（对齐通达信：窗口拉高线条变多、压低变少），
    // 约每 72px 一条，夹在 [3, 12] 之间；取"内侧 N 条"，首尾不贴 pane 边界。
    {
    const float main_h = state.main_pane.bottom - state.main_pane.top;
    const int kMainGridLines = std::clamp((int)std::lround(main_h / 72.f), 3, 12);
    for (int i = 0; i < kMainGridLines; ++i) {
        const float y = state.main_pane.top
                      + main_h * (float)(i + 1) / (float)(kMainGridLines + 1);
        commands.push_back(MakeDashedLine(0, y, plot_right, y, AppState::kGrid,
                                          kGridDash, 1.f, drawcmd::Z_GRID));

        wchar_t buffer[32];
        swprintf_s(buffer, L"%.2f", view.YToPrice(y));
        text_pool.emplace_back(buffer);
        commands.push_back(MakeText(w - AppState::kAxisRight + 4.f, y - 7.f, text_pool.back().c_str(),
                                    AppState::kText, drawcmd::Z_GRID));
    }
    }
    commands.push_back(MakeLineSeg(w - AppState::kAxisRight, 0, w - AppState::kAxisRight, h - AppState::kAxisBottom,
                                   AppState::kGrid, drawcmd::Z_GRID));

    // ---- 主图：K 线 + 叠加指标 ----
    // 右侧裁剪到 plot_right：主图绘图区右界（关筹码时=价格轴左缘；开筹码时=筹码面板左缘），
    // 蜡烛与叠加指标绝不画进筹码分布区（否则放大时蜡烛右半部会盖住筹码峰，任务修复）。
    commands.push_back(MakeClip(0, state.main_pane.top, plot_right, state.main_pane.bottom));
    {
        drawcmd::DrawCommand candle;
        candle.prim = drawcmd::Prim::KLine;
        candle.pane = 0;
        candle.z    = drawcmd::Z_KLINE;
        candle.values.bars  = &md.bars;
        candle.values.count = (int)md.bars.size();
        candle.style.bar_width = draw_w;
        candle.style.color  = AppState::kUp;
        candle.style.color2 = AppState::kDownCyan;
        candle.style.hollow = true;
        commands.push_back(candle);
    }

    // 回测买卖点：B 画在最低价下方、S 画在最高价上方（红买绿卖，A股口径）
    if (state.backtest_view.enabled) {
        for (const backtest::Trade& tr : state.backtest_view.trades) {
            auto mark = [&](int idx, const wchar_t* text, plat::Color color, bool below) {
                if (idx < 0 || idx >= static_cast<int>(md.bars.size())) return;
                const Bar& b = md.bars[idx];
                const float y = view.PriceToY(below ? b.low : b.high) + (below ? 13.f : -13.f);
                const float x = view.IndexToX(static_cast<float>(idx)) - 5.f;
                text_pool.emplace_back(text);
                commands.push_back(MakeText(x, y, text_pool.back().c_str(), color, drawcmd::Z_OVERLAY));
            };
            mark(tr.entry_index, L"B", AppState::kUp,   true);
            mark(tr.exit_index,  L"S", AppState::kDown, false);
        }
    }

    for (const ActiveIndicator& ov : state.overlays) {     // 主图可叠加多组指标
        if (ov.result.style_kind == indicator_catalog::StyleKind::Supertrend) {
            DrawSupertrend(state, ov, md, commands);       // 阶梯虚线 + 半透明填充带
            continue;
        }
        if (ov.result.style_kind == indicator_catalog::StyleKind::Sar) {
            DrawSar(state, ov, md, commands);              // 红/绿小圆圈叠加
            continue;
        }
        for (size_t line = 0; line < ov.result.lines.size(); ++line) {
            commands.push_back(MakeLineSeries(0, ov.result.lines[line], ov.result.colors[line]));
        }
    }

    // ---- 缠论主图标注（笔 / 线段 / 中枢 / 买卖点）----
    if (state.chan.enabled) {
        state.chan.line_buf.clear();
        chan::build_main_overlay_commands(state.chan.cache, view, state.chan.draw_cfg,
                                          commands, text_pool, state.chan.line_buf);
    }
    commands.push_back(MakeClipPop());

    // 主图叠加指标顶部图例（跟随光标显示 SAR / MA 等实时数值）
    DrawMainOverlayLegend(state, commands, text_pool);

    // 用户公式主图叠加（MYL 模式）：每条主图公式各自画 Line 输出（柱留给子图）
    for (auto& fstate : state.formulas) {
        if (fstate.enabled && fstate.placement_main) {
            DrawFormulaOverlay(state, fstate, commands, text_pool);
        }
    }

    // ---- 筹码分布（CYQ）：主图右侧竖直分布 + 底部统计信息（仅日线支持）----
    if (state.cost.enabled && state.period == AppState::kPeriodDay) {
        if (state.cost.cache.ok) {
            DrawCostDistribution(state, md, commands, text_pool);
        } else {
            // 截止日没有筹码（例如光标在第一根，通达信同样不显示）：
            // 只画面板底色，保持布局与配色稳定，不画任何分布条与统计。
            const float chart_bottom = (float)state.client_h - AppState::kAxisBottom;
            const float panel_bottom = (chart_bottom > state.main_pane.bottom)
                                           ? chart_bottom : state.main_pane.bottom;
            commands.push_back(MakeFillRect(plot_right, state.main_pane.top,
                                           w - AppState::kAxisRight, panel_bottom,
                                           AppState::kPanel, drawcmd::Z_OVERLAY));
        }
    }

    // ---- 子图 ----
    for (int s = 0; s < regular_sub; ++s) {
        const ActiveIndicator& item = state.sub_panes[(size_t)s];
        const int pane = s + 1;
        const drawcmd::PaneMapping& mapping = state.pane_maps[(size_t)pane];

        // 副图网格 + 右侧 Y 轴刻度（条数同样随高度动态，去掉 1 条缝以免挤）
        const float sub_h = mapping.bottom - mapping.top;
        const int   kSubGridLines = std::clamp((int)std::lround(sub_h / 72.f), 2, 6);
        for (int i = 1; i <= kSubGridLines; ++i) {
            const float y = mapping.top + sub_h * (float)i / (float)(kSubGridLines + 1);
            commands.push_back(MakeDashedLine(0, y, plot_right, y, AppState::kGrid,
                                              kGridDash, 1.f, drawcmd::Z_GRID));
            wchar_t buffer[32];
            FormatAxisValue(item.result.axis_format, mapping.YToValue(y), buffer, 32);
            text_pool.emplace_back(buffer);
            commands.push_back(MakeText(w - AppState::kAxisRight + 4.f, y - 7.f, text_pool.back().c_str(),
                                        AppState::kText, drawcmd::Z_OVERLAY));
        }

        commands.push_back(MakeClip(0, mapping.top, plot_right, mapping.bottom));

        if (item.result.show_zero_line) {
            const float y_zero = mapping.ValueToY(item.result.baseline);
            commands.push_back(MakeLineSeg(0, y_zero, w, y_zero, AppState::kGrid, drawcmd::Z_GRID));
        }


        // 绘制顺序：柱状线先画、折线后画（MACD 的柱子在两条均线之下，
        // 与通达信/参考前端一致）。数据列序仍是 DIF/DEA/MACD，只是分两趟提交。
        for (int pass = 0; pass < 2; ++pass) {
            for (size_t line = 0; line < item.result.lines.size(); ++line) {
                const bool is_line = (item.result.styles[line] == indicator_catalog::LineStyle::Line);
                if ((pass == 1) != is_line) continue;      // pass0: 柱，pass1: 线

                const std::vector<float>& values = item.result.lines[line];
                const uint8_t* color_index =
                    (line < item.bar_colors.size() && !item.bar_colors[line].empty())
                        ? item.bar_colors[line].data()
                        : nullptr;
                if (is_line) {
                    commands.push_back(MakeLineSeries(pane, values, item.result.colors[line]));
                } else {
                    // VOL / AMO / HSL（StyleKind::Vol）跌柱用青，与其余子图指标（MACD 等）的绿区分
                    const plat::Color c_down = (item.result.style_kind == indicator_catalog::StyleKind::Vol)
                                                    ? AppState::kDownCyan : AppState::kDown;
                    drawcmd::DrawCommand bar = MakeBarSeries(pane, values.empty() ? nullptr : values.data(),
                                                            (int)values.size(), color_index, draw_w,
                                                            AppState::kUp, c_down,
                                                            item.result.baseline, 1.f);
                    // 成交量风格（VOL / HSL）的柱：涨柱（红）空心，与 K 线阳线一致；跌柱（绿）实心
                    if (item.result.style_kind == indicator_catalog::StyleKind::Vol)
                        bar.style.hollow_up = true;
                    commands.push_back(std::move(bar));
                }
            }
        }

        // ---- 图例：指标标题 + 各条线在"光标处"的数值 ----
        // 跟随十字光标动态变化；没有光标时取最右一根（静态显示最新值，与通达信一致）
        {
            const int probe = view.HasCrosshair() ? view.CrossIndex() : last;
            float legend_x = 4.f;
            const float legend_right = plot_right - 6.f;   // 不压到右侧坐标轴/筹码面板

            if (!item.result.title.empty()) {
                commands.push_back(MakeText(legend_x, mapping.top + 1.f, item.result.title.c_str(),
                                            AppState::kText, drawcmd::Z_OVERLAY));
                legend_x += EstimateTextWidth(item.result.title) + 8.f;
            }

            for (size_t line = 0; line < item.result.lines.size(); ++line) {
                const std::vector<float>& values = item.result.lines[line];
                if (values.empty()) continue;

                int idx = probe;
                if (idx < 0) idx = 0;
                if (idx >= (int)values.size()) idx = (int)values.size() - 1;

                std::wstring entry;
                if (line < item.result.column_names.size())
                    entry = Utf8ToWide(item.result.column_names[line]);
                entry += L":";
                entry += FormatLegendValue(item.result.axis_format, values[(size_t)idx]);

                const float entry_w = EstimateTextWidth(entry);
                if (legend_x + entry_w > legend_right) break;      // 放不下就不画了
                text_pool.push_back(entry);
                const plat::Color color = (line < item.result.colors.size())
                                               ? item.result.colors[line]
                                               : AppState::kText;
                commands.push_back(MakeText(legend_x, mapping.top + 1.f, text_pool.back().c_str(),
                                            color, drawcmd::Z_OVERLAY));
                legend_x += entry_w + 10.f;
            }
        }

        commands.push_back(MakeClipPop());
    }

    // 用户公式子图（MYS 模式）：每条非主图公式各占一格（与指标子图同构）
    {
        int slot = regular_sub;
        for (auto& fstate : state.formulas) {
            if (!(fstate.enabled && !fstate.placement_main)) continue;
            DrawFormulaSubPane(state, commands, text_pool, slot + 1,
                               state.sub_rects[(size_t)slot], fstate, draw_w);
            ++slot;
        }
    }

    // 回测副图（净值/回撤）：独立模块绘制
    backtest_panes::Draw(state, md.bars, commands, text_pool, plot_right, bar_w);

    // ---- pane 分隔线 ----
    for (int s = 0; s < sub_count; ++s) {
        const float y = state.sub_rects[(size_t)s].top - 2.f;
        commands.push_back(MakeLineSeg(0, y, plot_right, y, AppState::kGrid, drawcmd::Z_GRID));
    }

    // ---- 底部时间轴 ----
    {
        const float plot_w = plot_right;
        // 间隔按真实柱宽算：缩到全历史时柱宽可小于 1px，用 1px 兜底会让日期挤成一团
        int step = std::max(1, (int)std::ceil(96.f / std::max(bar_w, 0.01f)));
        int index = (first / step) * step;
        if (index < first) index += step;
        const float text_y = (float)state.client_h - AppState::kAxisBottom + 2.f;
        const float tick_from = (sub_count > 0) ? state.sub_rects.back().bottom : state.main_pane.bottom;
        for (; index <= last; index += step) {
            const float x = view.IndexToX((float)index);
            if (x < 0.f || x > plot_w) continue;
            commands.push_back(MakeLineSeg(x, tick_from, x, tick_from + 3.f, AppState::kGrid, drawcmd::Z_GRID));
            wchar_t buffer[32];
            FormatDate(md.bars[(size_t)index].time, buffer, 32);
            text_pool.emplace_back(buffer);
            commands.push_back(MakeText(x - 34.f, text_y, text_pool.back().c_str(),
                                        AppState::kText, drawcmd::Z_OVERLAY));
        }
    }

    // ---- 当前标的名称 + 代码：顶部工具栏右上（持久显示；十字光标 OHLC 在其左侧让位）----
    // 股票 / 指数共用同一张表（sh000001=上证指数 等），取不到名时降级为只显示代码。
    float symbol_label_w = 0.f;
    {
        const std::wstring sname = symbol_index::NameOf(state.data_symbol);
        std::wstring label;
        if (!sname.empty())
            label = sname + L"  " + std::wstring(state.data_symbol.begin(), state.data_symbol.end());
        else if (!state.data_symbol.empty())
            label = std::wstring(state.data_symbol.begin(), state.data_symbol.end());
        if (!label.empty()) {
            text_pool.push_back(label);
            symbol_label_w = EstimateTextWidth(label);
            commands.push_back(MakeText((float)w - 8.f - symbol_label_w, AppState::kTopBand * 0.5f - 6.f,
                                       text_pool.back().c_str(), AppState::kText, drawcmd::Z_CURSOR));
        }
    }

    // ---- 十字光标 ----
    if (view.HasCrosshair()) {
        const float cross_x = view.CrossX();
        const float cross_y = view.CrossY();
        commands.push_back(MakeLineSeg(cross_x, 0, cross_x, h, AppState::kCross, drawcmd::Z_CURSOR));
        if (cross_y >= state.main_pane.top && cross_y <= state.main_pane.bottom)
            commands.push_back(MakeLineSeg(0, cross_y, w, cross_y, AppState::kCross, drawcmd::Z_CURSOR));

        const int index = view.CrossIndex();
        if (index >= 0 && index < (int)md.bars.size()) {
            const Bar& bar = md.bars[(size_t)index];
            // 涨幅基准取前一根收盘价（首根用自身开盘价），价格后括号内为相对涨幅
            const float base = (index > 0) ? md.bars[(size_t)index - 1].close : bar.open;
            const auto pct = [base](float price) -> float {
                return (base > 0.f) ? (price / base - 1.f) * 100.f : 0.f;
            };
            wchar_t buffer[256];
            swprintf_s(buffer, L"Date %lld  O %.2f(%+.1f%%)  H %.2f(%+.1f%%)  L %.2f(%+.1f%%)  C %.2f(%+.1f%%)",
                       (long long)bar.time,
                       bar.open,  pct(bar.open),
                       bar.high,  pct(bar.high),
                       bar.low,   pct(bar.low),
                       bar.close, pct(bar.close));
            text_pool.emplace_back(buffer);
            // 左移到工具栏按钮右侧，不再顶到右边股票名称处
            const float date_x = toolbar_right + 8.f;
            commands.push_back(MakeText(date_x, AppState::kTopBand * 0.5f - 6.f,
                                       text_pool.back().c_str(), AppState::kText, drawcmd::Z_CURSOR));
        }
    }

    // ---- 框选矩形 ----
    if (state.sel_dragging) {
        const float x1 = (float)((state.sel_start_x < state.sel_cur_x) ? state.sel_start_x : state.sel_cur_x);
        const float x2 = (float)((state.sel_start_x < state.sel_cur_x) ? state.sel_cur_x : state.sel_start_x);
        const float y1 = (float)((state.sel_start_y < state.sel_cur_y) ? state.sel_start_y : state.sel_cur_y);
        const float y2 = (float)((state.sel_start_y < state.sel_cur_y) ? state.sel_cur_y : state.sel_start_y);
        commands.push_back(MakeFillRect(x1, y1, x2, y2, AppState::kSelFill, drawcmd::Z_OVERLAY));
        commands.push_back(MakeStrokeRect(x1, y1, x2, y2, AppState::kSelStroke, 1.f, drawcmd::Z_OVERLAY));
    }

    // ---- 键盘命令面板（键盘精灵）：锚定右下角，贴时间轴上方（与通达信一致）----
    if (state.palette_active) {
        const float row_h   = 20.f;
        const int   max_rows = 8;
        const int   row_count = std::min((int)state.palette_matches.size(), max_rows);
        const PaletteRect palette = ComputePaletteRect(state);
        const float panel_x = palette.x0;
        const float panel_y = palette.y0;
        const float panel_w = palette.x1 - palette.x0;
        const float panel_h = palette.y1 - palette.y0;

        commands.push_back(MakeFillRect(panel_x, panel_y, panel_x + panel_w, panel_y + panel_h,
                                        AppState::kPanel, drawcmd::Z_CURSOR));
        commands.push_back(MakeStrokeRect(panel_x, panel_y, panel_x + panel_w, panel_y + panel_h,
                                          AppState::kCross, 1.f, drawcmd::Z_CURSOR));

        // 输入行
        text_pool.push_back(L"> " + state.palette_text + L"_");
        commands.push_back(MakeText(panel_x + 6.f, panel_y + 4.f, text_pool.back().c_str(),
                                    AppState::kGold, drawcmd::Z_CURSOR));

        // 候选列表（标的 + 指标混排）
        for (int r = 0; r < row_count; ++r) {
            const AppState::PaletteEntry& item = state.palette_matches[(size_t)r];
            const float row_y = panel_y + row_h * (float)(r + 1) + 2.f;

            if (r == state.palette_sel) {
                commands.push_back(MakeFillRect(panel_x + 3.f, row_y - 1.f,
                                                panel_x + panel_w - 3.f, row_y + row_h - 3.f,
                                                AppState::kPanelSel, drawcmd::Z_CURSOR));
            }

            std::wstring row;
            if (item.kind == 1) {
                // 标的：代码 + 中文名 + 拼音缩写
                row = item.symbol + L"   " + item.name;
                if (!item.abbrev.empty()) row += L"   " + item.abbrev;
                row += L"   [换股]";
            } else if (item.kind == 2) {
                // 用户公式（DSL）
                row = item.name + L"   [公式]";
                if (item.uf_main) row += L"   [主图]";
            } else if (item.kind == 3) {
                // 命令开关（CMF 筹码分布 / CHAN 缠论标注）
                row = item.name + L"   [开关]   " + item.abbrev;
            } else {
                const indicator_catalog::Entry& entry = indicator_catalog::At(item.index);
                row = std::wstring(entry.code) + L"   " + entry.name;
                if (entry.placement == indicator_catalog::Placement::MainOverlay) row += L"   [主图]";
            }
            text_pool.push_back(row);
            commands.push_back(MakeText(panel_x + 8.f, row_y, text_pool.back().c_str(),
                                        AppState::kText, drawcmd::Z_CURSOR));
        }

        if (row_count == 0) {
            text_pool.emplace_back(L"（无匹配指标/标的/公式）");
            commands.push_back(MakeText(panel_x + 8.f, panel_y + row_h + 2.f,
                                        text_pool.back().c_str(), AppState::kText, drawcmd::Z_CURSOR));
        }
    }

    // ---- 参数面板（指标参数实时调节）----
    {
        const ParamPanelLayout L = ComputeParamPanel(state);
        if (L.visible) {
            const int catalog = state.param_panel_catalog;
            commands.push_back(MakeFillRect(L.x0, L.y0, L.x1, L.y1, AppState::kPanel, drawcmd::Z_CURSOR));
            commands.push_back(MakeStrokeRect(L.x0, L.y0, L.x1, L.y1, AppState::kCross, 1.f,
                                              drawcmd::Z_CURSOR));

            // 标题（含当前参数；过长已在布局阶段截断）
            text_pool.push_back(L.title);
            commands.push_back(MakeText(L.x0 + 4.f, L.y0 + 2.f, text_pool.back().c_str(),
                                        AppState::kGold, drawcmd::Z_CURSOR));

            // 关闭 / 移除按钮
            commands.push_back(MakeFillRect(L.close_x0, L.close_y0, L.close_x1, L.close_y1,
                                            AppState::kPanelSel, drawcmd::Z_CURSOR));
            text_pool.emplace_back(L"×");
            commands.push_back(MakeText(L.close_x0 + 4.f, L.close_y0 + 1.f,
                                        text_pool.back().c_str(), AppState::kText, drawcmd::Z_CURSOR));

            const indicator_catalog::ParamSet& params = state.indicator_params[(size_t)catalog];
            const std::vector<indicator_catalog::ParamSpec>& schema = indicator_catalog::ParamSchema(catalog);
            if (state.param_row_bindings.empty()) {
                text_pool.emplace_back(L"（该指标无参数）");
                commands.push_back(MakeText(L.x0 + 4.f, L.y0 + 26.f,
                                            text_pool.back().c_str(), AppState::kText, drawcmd::Z_CURSOR));
            } else {
                // 每行：按参数类型画对应控件
                for (size_t i = 0; i < L.rows.size(); ++i) {
                    const ParamRowRects& r = L.rows[i];
                    const AppState::ParamRowBinding& binding = state.param_row_bindings[i];
                    const indicator_catalog::ParamSpec& spec = schema[(size_t)binding.param_index];
                    const indicator_catalog::ParamSlot& slot = params.slots[(size_t)binding.param_index];
                    const bool editing = (state.param_edit_row == (int)i &&
                                          state.param_edit_catalog == catalog);

                    // 名称（列表型带序号）
                    text_pool.push_back(ParamRowLabel(spec, binding.item_index));
                    commands.push_back(MakeText(L.x0 + 4.f, r.input_y0 + 2.f,
                                                text_pool.back().c_str(), AppState::kText, drawcmd::Z_CURSOR));

                    if (spec.type == indicator_catalog::ParamType::Bool) {
                        // 复选框（点击直接切换，不进文本编辑态）
                        const float bx = r.input_x0 + 2.f;
                        const float by = r.input_y0 + 2.f;
                        const float bs = 14.f;
                        commands.push_back(MakeFillRect(bx, by, bx + bs, by + bs,
                                                        AppState::kBg, drawcmd::Z_CURSOR));
                        commands.push_back(MakeStrokeRect(bx, by, bx + bs, by + bs,
                                                          AppState::kText, 1.f, drawcmd::Z_CURSOR));
                        if (slot.flag) {
                            commands.push_back(MakeLineSeg(bx + 3.f, by + 7.f, bx + 6.f, by + 11.f,
                                                          AppState::kGold, drawcmd::Z_CURSOR));
                            commands.push_back(MakeLineSeg(bx + 6.f, by + 11.f, bx + 11.f, by + 3.f,
                                                          AppState::kGold, drawcmd::Z_CURSOR));
                        }
                        continue;
                    }

                    // 输入框（数字 / 枚举共用）
                    commands.push_back(MakeFillRect(r.input_x0, r.input_y0, r.input_x1, r.input_y1,
                                                    editing ? AppState::kPanelSel : AppState::kBg,
                                                    drawcmd::Z_CURSOR));
                    commands.push_back(MakeStrokeRect(r.input_x0, r.input_y0, r.input_x1, r.input_y1,
                                                      editing ? AppState::kGold : AppState::kText, 1.f,
                                                      drawcmd::Z_CURSOR));

                    // 输入框内文本（与布局测宽共用 ParamRowValueText，保证宽度与内容一致）
                    const std::wstring* edit_text = editing ? &state.param_edit_text : nullptr;
                    text_pool.push_back(ParamRowValueText(spec, slot, binding.item_index, edit_text));                    commands.push_back(MakeText(r.input_x0 + 4.f, r.input_y0 + 2.f,
                                                text_pool.back().c_str(), AppState::kText, drawcmd::Z_CURSOR));
                }

                // [−][+] 快速微调（数值=增减，枚举=上/下一个候选）
                for (const ParamButton& b : L.buttons) {
                    commands.push_back(MakeFillRect(b.x0, b.y0, b.x1, b.y1,
                                                    AppState::kPanelSel, drawcmd::Z_CURSOR));
                    text_pool.emplace_back(b.action == 1 ? L"+" : L"-");
                    commands.push_back(MakeText(b.x0 + 5.f, b.y0 + 1.f, text_pool.back().c_str(),
                                                AppState::kText, drawcmd::Z_CURSOR));
                }

                // 删除该列表项
                for (const ParamRowRects& r : L.rows) {
                    if (!r.has_del) continue;
                    commands.push_back(MakeFillRect(r.del_x0, r.del_y0, r.del_x1, r.del_y1,
                                                    AppState::kPanelSel, drawcmd::Z_CURSOR));
                    text_pool.emplace_back(L"x");
                    commands.push_back(MakeText(r.del_x0 + 3.f, r.del_y0 + 1.f, text_pool.back().c_str(),
                                                AppState::kText, drawcmd::Z_CURSOR));
                }

                // 追加一个列表项
                for (const ParamRowRects& r : L.rows) {
                    if (!r.has_add) continue;
                    commands.push_back(MakeFillRect(r.add_x0, r.add_y0, r.add_x1, r.add_y1,
                                                    AppState::kPanelSel, drawcmd::Z_CURSOR));
                    text_pool.emplace_back(L"+");
                    commands.push_back(MakeText(r.add_x0 + 9.f, r.add_y0 + 1.f, text_pool.back().c_str(),
                                                AppState::kGold, drawcmd::Z_CURSOR));
                }
            }
        }
    }
}

// ============================================================
// 用户公式（DSL）渲染辅助
// ============================================================
// 主图叠加：只画 Line 输出（柱类 COLORSTICK 留给子图）；带线宽 + 顶部图例
static void DrawFormulaOverlay(AppState& state, const formula_host::FormulaState& fstate,
                               std::vector<drawcmd::DrawCommand>& commands,
                               std::deque<std::wstring>& text_pool) {
    const indicator_catalog::Result& result = fstate.result;
    const ChartView& view = state.view();
    const int last  = view.LastVisibleIndex();
    const int probe = view.HasCrosshair() ? view.CrossIndex() : last;

    float legend_x = 4.f;
    const float legend_right = (float)state.view().PlotRight() - 6.f;
    if (!result.title.empty()) {
        commands.push_back(MakeText(legend_x, state.main_pane.top + 1.f, result.title.c_str(),
                                    AppState::kText, drawcmd::Z_OVERLAY));
        legend_x += EstimateTextWidth(result.title) + 8.f;
    }
    for (size_t line = 0; line < result.lines.size(); ++line) {
        if (result.styles[line] != indicator_catalog::LineStyle::Line) continue;  // 柱留给子图
        const std::vector<float>& values = result.lines[line];

        // NODRAW：不画线（数值仍进图例）
        const bool do_draw = !(line < result.draw_flags.size() && !result.draw_flags[line]);
        if (do_draw) {
            drawcmd::DrawCommand cmd;
            cmd.prim = drawcmd::Prim::Line;
            cmd.pane = 0;
            cmd.z    = drawcmd::Z_SERIES;
            cmd.values.y1 = values.data();
            cmd.values.count = (int)values.size();
            cmd.style.color  = result.colors[line];
            cmd.style.stroke = (line < result.line_widths.size()) ? result.line_widths[line] : 1.f;
            commands.push_back(cmd);
        }

        if (values.empty()) continue;
        int idx = probe; if (idx < 0) idx = 0; if (idx >= (int)values.size()) idx = (int)values.size() - 1;
        std::wstring entry = Utf8ToWide(result.column_names[line]);
        entry += L":";
        entry += FormatLegendValue(result.axis_format, values[(size_t)idx]);
        const float entry_w = EstimateTextWidth(entry);
        if (legend_x + entry_w > legend_right) break;
        text_pool.push_back(entry);
        commands.push_back(MakeText(legend_x, state.main_pane.top + 1.f, text_pool.back().c_str(),
                                    result.colors[line], drawcmd::Z_OVERLAY));
        legend_x += entry_w + 10.f;
    }
}

// 子图：网格 + 裁剪 + 两趟线/柱 + 0 轴 + 图例（与现有指标子图一致）
static void DrawFormulaSubPane(AppState& state,
                                std::vector<drawcmd::DrawCommand>& commands,
                                std::deque<std::wstring>& text_pool,
                                int pane, const PaneRect& rect,
                                const formula_host::FormulaState& fstate, float draw_w) {
    const indicator_catalog::Result& result = fstate.result;
    const ChartView& view = state.view();
    const int first = view.FirstVisibleIndex();
    const int last  = view.LastVisibleIndex();
    if (last < first) return;

    const drawcmd::PaneMapping& mapping = state.pane_maps[(size_t)pane];
    const float sub_h = rect.bottom - rect.top;
    const int   kSubGridLines = std::clamp((int)std::lround(sub_h / 72.f), 2, 6);
    for (int i = 1; i <= kSubGridLines; ++i) {
        const float y = rect.top + sub_h * (float)i / (float)(kSubGridLines + 1);
        commands.push_back(MakeDashedLine(0, y, (float)state.view().PlotRight(), y,
                                          AppState::kGrid, 4.f, 1.f, drawcmd::Z_GRID));
        wchar_t buffer[32];
        FormatAxisValue(result.axis_format, mapping.YToValue(y), buffer, 32);
        text_pool.emplace_back(buffer);
        commands.push_back(MakeText((float)state.client_w - AppState::kAxisRight + 4.f, y - 7.f,
                                    text_pool.back().c_str(), AppState::kText, drawcmd::Z_OVERLAY));
    }

    commands.push_back(MakeClip(0, rect.top, (float)state.view().PlotRight(), rect.bottom));
    if (result.show_zero_line) {
        const float y_zero = mapping.ValueToY(result.baseline);
        commands.push_back(MakeLineSeg(0, y_zero, (float)state.client_w, y_zero, AppState::kGrid, drawcmd::Z_GRID));
    }

    // 两趟：pass0 柱，pass1 线（MACD 柱子在均线之下，与通达信一致）
    for (int pass = 0; pass < 2; ++pass) {
        for (size_t line = 0; line < result.lines.size(); ++line) {
            // NODRAW：仅输出数值（图例已显示），不绘制线/柱
            if (line < result.draw_flags.size() && !result.draw_flags[line]) continue;
            const bool is_line = (result.styles[line] == indicator_catalog::LineStyle::Line);
            if ((pass == 1) != is_line) continue;

            const std::vector<float>& values = result.lines[line];
            // DRAWICON：数据坐标箭头（条件成立的根上画↑），不按柱绘制。
            if (line < result.column_names.size() && result.column_names[line] == "DRAWICON") {
                const plat::Color col = (line < result.colors.size()) ? result.colors[line] : AppState::kUp;
                for (int i = first; i <= last && i < (int)values.size(); ++i) {
                    if (!IsValid(values[i])) continue;
                    const float x = mapping.IndexToX((float)i);
                    const float y = mapping.ValueToY(values[i]);
                    commands.push_back(MakeLineSeg(x, y + 7.f, x, y - 6.f, col, drawcmd::Z_SERIES));
                    commands.push_back(MakeLineSeg(x, y - 6.f, x - 4.f, y + 1.f, col, drawcmd::Z_SERIES));
                    commands.push_back(MakeLineSeg(x, y - 6.f, x + 4.f, y + 1.f, col, drawcmd::Z_SERIES));
                }
                continue;
            }
            if (is_line) {
                drawcmd::DrawCommand cmd;
                cmd.prim = drawcmd::Prim::Line;
                cmd.pane = pane;
                cmd.z    = drawcmd::Z_SERIES;
                cmd.values.y1 = values.data();
                cmd.values.count = (int)values.size();
                cmd.style.color  = result.colors[line];
                cmd.style.stroke = (line < result.line_widths.size()) ? result.line_widths[line] : 1.f;
                commands.push_back(cmd);
            } else {
                const uint8_t* color_index =
                    (line < fstate.bar_colors.size() && !fstate.bar_colors[line].empty())
                        ? fstate.bar_colors[line].data() : nullptr;
                // 无取色掩码（STICKLINE 带自己的 COLORxxx）= 单色柱：
                // 直接用它自己的颜色画全部柱，而不是红涨绿跌双色。
                // VOL / AMO / HSL（StyleKind::Vol）跌柱用青，其余（MACD 等）跌柱用绿。
                plat::Color c_up = AppState::kUp;
                plat::Color c_down = (result.style_kind == indicator_catalog::StyleKind::Vol)
                                          ? AppState::kDownCyan : AppState::kDown;
                if (!color_index && line < result.colors.size()) {
                    c_up = c_down = result.colors[line];
                }
                const bool  hollow =
                    (line < result.bar_hollow.size()) ? (result.bar_hollow[line] != 0) : false;
                // 柱宽：**不接** STICKLINE 的 WIDTH。依据 09_STICKLINE反汇编与实现.md §7.1，
                // 通达信的柱宽由「窗口宽/(组数+1)/点数」决定（钳 2~46px），WIDTH 并不参与；
                // 而 DrawCommand 里 bar_ratio>0 会**替代** bar_width（宽=柱距×ratio），
                // 传 0.2 会把柱子压成 1~2px（实心看不出、空心描边直接消失）。
                // 柱体起点：STICKLINE 的 PRICE1 序列（逐根）。空则用统一 baseline。
                const std::vector<float>* base_line =
                    (line < result.bar_base_lines.size()) ? &result.bar_base_lines[line] : nullptr;
                const float* base_ptr =
                    (base_line && !base_line->empty()) ? base_line->data() : nullptr;
                // 柱宽：通达信 CChartBarSerie::GetBarRectangle 反编译得柱宽 = 半个 X 间距
                // （iVar15 = (right-left)/2）；满宽画会让相邻柱连成一片色带。
                // 柱高下限 2px（同上：if (height < 2) 补到 2）。
                const float bar_w = state.pane_maps[(size_t)pane].bar_spacing * 0.5f;
                commands.push_back(MakeBarSeries(pane, values.empty() ? nullptr : values.data(),
                                                (int)values.size(), color_index, bar_w,
                                                c_up, c_down,
                                                result.baseline, 2.f, hollow, 0.f,
                                                AppState::kPanel, base_ptr));
            }
        }
    }

    // 图例
    {
        const int probe = view.HasCrosshair() ? view.CrossIndex() : last;
        float legend_x = 4.f;
        const float legend_right = (float)state.view().PlotRight() - 6.f;
        if (!result.title.empty()) {
            commands.push_back(MakeText(legend_x, rect.top + 1.f, result.title.c_str(),
                                        AppState::kText, drawcmd::Z_OVERLAY));
            legend_x += EstimateTextWidth(result.title) + 8.f;
        }
        for (size_t line = 0; line < result.lines.size(); ++line) {
            // 绘图语句（STICKLINE 等）只画柱、不输出数值 -> 不进图例
            if (line < result.legend_flags.size() && !result.legend_flags[line]) continue;
            const std::vector<float>& values = result.lines[line];
            if (values.empty()) continue;
            int idx = probe; if (idx < 0) idx = 0; if (idx >= (int)values.size()) idx = (int)values.size() - 1;
            std::wstring entry = Utf8ToWide(result.column_names[line]);
            entry += L":";
            entry += FormatLegendValue(result.axis_format, values[(size_t)idx]);
            const float entry_w = EstimateTextWidth(entry);
            if (legend_x + entry_w > legend_right) break;
            text_pool.push_back(entry);
            const plat::Color color = (line < result.colors.size()) ? result.colors[line] : AppState::kText;
            commands.push_back(MakeText(legend_x, rect.top + 1.f, text_pool.back().c_str(),
                                        color, drawcmd::Z_OVERLAY));
            legend_x += entry_w + 10.f;
        }
    }

    commands.push_back(MakeClipPop());
}

// ============================================================
// 渲染入口
// ============================================================
void DrawChart(AppState& state) {
    auto md = state.LockMarketData();
    if (!md) return;
    state.view().SetData(&md->bars);     // 每帧绑定快照中的 bars（后台换数据后自动跟随）

    std::vector<drawcmd::DrawCommand> commands;
    commands.reserve(220);
    std::deque<std::wstring> text_pool;      // 指令里的 text 指针指向这里（deque 引用稳定）

    // 指令里的 mask / color_index / 常量参数指向这两块存储，生命周期覆盖 Execute
    std::vector<std::vector<uint8_t>> mask_scratch;
    std::vector<std::vector<float>>   float_scratch;

    BuildFrame(state, *md, commands, text_pool, &mask_scratch, &float_scratch);
    drawcmd::Execute(state.renderer(), commands,
                     state.pane_maps.empty() ? nullptr : state.pane_maps.data(),
                     (int)state.pane_maps.size(),
                     state.view().FirstVisibleIndex(), state.view().LastVisibleIndex());
}

// ============================================================
// 离屏渲染导出（切换渲染器到离屏目标，渲染后恢复）
// ============================================================
int DumpFrame(AppState& state, const std::wstring& png_path) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    Renderer offscreen;
    Renderer* saved = &state.renderer();
    state.SetRenderer(&offscreen);

    if (!offscreen.InitOffscreen((plat::u32)state.client_w, (plat::u32)state.client_h)) {
        state.SetRenderer(saved);
        CoUninitialize();
        return 2;
    }

    offscreen.Begin();
    DrawChart(state);
    offscreen.End();

    const bool png_ok = offscreen.SaveToPng(png_path.c_str());
    std::wstring raw_path = png_path + L".raw";
    const bool raw_ok = offscreen.SaveRawBgra(raw_path.c_str());

    offscreen.Shutdown();
    state.SetRenderer(saved);
    CoUninitialize();
    return (png_ok && raw_ok) ? 0 : 3;
}

} // namespace painter
