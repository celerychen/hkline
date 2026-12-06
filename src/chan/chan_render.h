#pragma once
// ============================================================
// chan_render：缠论主图标注绘制适配
//   把 ChanResult 转成工程 drawcmd 命令（笔/线段折线、中枢矩形、买卖点标记+文字）
//   依赖工程 ChartView / DrawCommand / KLineData
// ============================================================
#include <deque>
#include "platform/Types.h"
#include <string>
#include <vector>

#include "../core/ChartView.h"
#include "../core/DrawCommand.h"
#include "../core/KLineData.h"
#include "chan.h"

namespace chan {

// 主图标注绘制配置
struct ChanDrawConfig {
    bool draw_bi = true;         // 画笔
    bool draw_seg = true;        // 画线段
    bool draw_segseg = false;    // 画线段的线段
    bool draw_zs = true;         // 画笔中枢
    bool draw_segzs = false;     // 画线段中枢
    bool draw_bsp = true;        // 画买卖点

    // 颜色（0~255）
    unsigned bi_r = 235, bi_g = 235, bi_b = 235;            // 笔：白
    unsigned seg_r = 255, seg_g = 200, seg_b = 40;          // 线段：金
    unsigned zs_r = 240, zs_g = 160, zs_b = 80;             // 笔中枢：橙
    unsigned segzs_r = 180, segzs_g = 120, segzs_b = 255;   // 线段中枢：紫
    unsigned buy_r = 240, buy_g = 70, buy_b = 70;           // 买点：红
    unsigned sell_r = 40, sell_g = 200, sell_b = 120;       // 卖点：绿

    float bi_stroke = 1.0f;      // 笔线宽
    float seg_stroke = 2.0f;     // 线段线宽
    float zs_fill_alpha = 0.10f; // 中枢填充透明度
};

// 生成主图标注命令。
// line_buf 为折线数据缓冲（长度=K线数、含 NaN），其生命周期须覆盖命令 Execute。
void build_main_overlay_commands(
    const ChanResult& res,
    const ChartView& view,
    const ChanDrawConfig& cfg,
    std::vector<drawcmd::DrawCommand>& commands,
    std::deque<std::wstring>& text_pool,
    std::vector<std::vector<float>>& line_buf);

}  // namespace chan
