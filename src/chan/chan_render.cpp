#include "chan_render.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace chan {

static inline D2D1_COLOR_F make_color(unsigned r, unsigned g, unsigned b, float a = 1.f) {
    D2D1_COLOR_F c;
    c.r = (float)r / 255.f;
    c.g = (float)g / 255.f;
    c.b = (float)b / 255.f;
    c.a = a;
    return c;
}

static std::wstring utf8_to_wide(const std::string& s) {
    if (s.empty()) return std::wstring();
    int need = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    if (need <= 1) return std::wstring();
    std::wstring out((size_t)need - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &out[0], need);
    return out;
}

// 一条折线：给定有序端点 (原始索引, 价格)，其余索引填 NaN
static void push_polyline(
    const std::vector<std::pair<int, float>>& pts, float stroke, const D2D1_COLOR_F& color,
    int bar_count, std::vector<std::vector<float>>& line_buf,
    std::vector<drawcmd::DrawCommand>& commands) {
    if (pts.size() < 2 || bar_count <= 0) return;
    line_buf.emplace_back((size_t)bar_count, std::numeric_limits<float>::quiet_NaN());
    std::vector<float>& y = line_buf.back();
    for (const auto& p : pts) {
        if (p.first >= 0 && p.first < bar_count) y[(size_t)p.first] = p.second;
    }
    drawcmd::DrawCommand cmd;
    cmd.prim = drawcmd::Prim::Line;
    cmd.pane = 0;
    cmd.z = drawcmd::Z_OVERLAY;
    cmd.values.y1 = y.data();
    cmd.values.count = (int)y.size();
    cmd.style.color = color;
    cmd.style.stroke = stroke;
    commands.push_back(cmd);
}

// 中枢：数据坐标矩形 → 屏幕坐标矩形（alpha>0 时半透明填充）
static void push_zs_rect(float x0, float x1, float price_low, float price_high,
                         const D2D1_COLOR_F& color, float alpha, float stroke, float dash,
                         const ChartView& view, std::vector<drawcmd::DrawCommand>& commands) {
    if (x1 < x0) std::swap(x0, x1);
    float y_low = view.PriceToY(price_low);
    float y_high = view.PriceToY(price_high);
    float y0 = std::min(y_low, y_high);
    float y1 = std::max(y_low, y_high);

    if (alpha > 0.f) {
        drawcmd::DrawCommand fill;
        fill.prim = drawcmd::Prim::FillRect;
        fill.z = drawcmd::Z_SERIES;
        fill.rect[0] = x0; fill.rect[1] = y0; fill.rect[2] = x1; fill.rect[3] = y1;
        fill.style.color = D2D1_COLOR_F{ color.r, color.g, color.b, alpha };
        commands.push_back(fill);
    }

    drawcmd::DrawCommand rc;
    rc.prim = drawcmd::Prim::StrokeRect;
    rc.z = drawcmd::Z_OVERLAY;
    rc.rect[0] = x0; rc.rect[1] = y0; rc.rect[2] = x1; rc.rect[3] = y1;
    rc.style.color = color;
    rc.style.stroke = stroke;
    rc.style.dash = dash;
    commands.push_back(rc);
}

void build_main_overlay_commands(
    const ChanResult& res,
    const ChartView& view,
    const ChanDrawConfig& cfg,
    std::vector<drawcmd::DrawCommand>& commands,
    std::deque<std::wstring>& text_pool,
    std::vector<std::vector<float>>& line_buf) {
    const KLineSeries* bars = view.Data();
    if (bars == nullptr || bars->empty()) return;
    const int bar_count = (int)bars->size();

    const D2D1_COLOR_F bi_color = make_color(cfg.bi_r, cfg.bi_g, cfg.bi_b);
    const D2D1_COLOR_F seg_color = make_color(cfg.seg_r, cfg.seg_g, cfg.seg_b);
    const D2D1_COLOR_F zs_color = make_color(cfg.zs_r, cfg.zs_g, cfg.zs_b);
    const D2D1_COLOR_F segzs_color = make_color(cfg.segzs_r, cfg.segzs_g, cfg.segzs_b);
    const D2D1_COLOR_F buy_color = make_color(cfg.buy_r, cfg.buy_g, cfg.buy_b);
    const D2D1_COLOR_F sell_color = make_color(cfg.sell_r, cfg.sell_g, cfg.sell_b);
    const float nan = std::numeric_limits<float>::quiet_NaN();

    // ---- 中枢（主矩形 + 子中枢；垫在笔/线段之下）----
    if (cfg.draw_zs) {
        for (const auto& zs : res.zs_list) {
            if (zs.is_one_bi) continue;                       // 单笔中枢默认不画
            float x0 = view.IndexToX((float)zs.begin_klu);
            float x1 = view.IndexToX((float)zs.end_klu);
            float dash = zs.is_sure ? 0.f : 4.f;              // 未确定中枢虚线
            push_zs_rect(x0, x1, zs.low, zs.high, zs_color, cfg.zs_fill_alpha, 1.5f, dash, view, commands);
            for (const auto& sub : zs.sub_zs) {               // 扩张/嵌套的子中枢（细线）
                float sx0 = view.IndexToX((float)sub.begin_klu);
                float sx1 = view.IndexToX((float)sub.end_klu);
                float sdash = sub.is_sure ? 0.f : 4.f;
                push_zs_rect(sx0, sx1, sub.low, sub.high, zs_color, 0.f, 0.8f, sdash, view, commands);
            }
        }
    }
    if (cfg.draw_segzs) {
        for (const auto& zs : res.segzs_list) {
            if (zs.is_one_bi) continue;
            float x0 = view.IndexToX((float)zs.begin_klu);
            float x1 = view.IndexToX((float)zs.end_klu);
            float dash = zs.is_sure ? 0.f : 4.f;
            push_zs_rect(x0, x1, zs.low, zs.high, segzs_color, cfg.zs_fill_alpha, 2.0f, dash, view, commands);
            for (const auto& sub : zs.sub_zs) {
                float sx0 = view.IndexToX((float)sub.begin_klu);
                float sx1 = view.IndexToX((float)sub.end_klu);
                float sdash = sub.is_sure ? 0.f : 4.f;
                push_zs_rect(sx0, sx1, sub.low, sub.high, segzs_color, 0.f, 1.0f, sdash, view, commands);
            }
        }
    }

    // ---- 笔 ----
    if (cfg.draw_bi && !res.bi_list.empty()) {
        std::vector<std::pair<int, float>> pts;
        pts.reserve(res.bi_list.size() + 1);
        for (const auto& b : res.bi_list) pts.push_back({b.begin_klu, b.begin_val});
        pts.push_back({res.bi_list.back().end_klu, res.bi_list.back().end_val});
        push_polyline(pts, cfg.bi_stroke, bi_color, bar_count, line_buf, commands);
    }

    // ---- 线段 ----
    if (cfg.draw_seg && !res.seg_list.empty()) {
        std::vector<std::pair<int, float>> pts;
        pts.reserve(res.seg_list.size() + 1);
        for (const auto& s : res.seg_list) pts.push_back({s.begin_klu, s.begin_val});
        pts.push_back({res.seg_list.back().end_klu, res.seg_list.back().end_val});
        push_polyline(pts, cfg.seg_stroke, seg_color, bar_count, line_buf, commands);
    }

    // ---- 线段的线段 ----
    if (cfg.draw_segseg && !res.segseg_list.empty()) {
        std::vector<std::pair<int, float>> pts;
        pts.reserve(res.segseg_list.size() + 1);
        for (const auto& s : res.segseg_list) pts.push_back({s.begin_klu, s.begin_val});
        pts.push_back({res.segseg_list.back().end_klu, res.segseg_list.back().end_val});
        push_polyline(pts, cfg.seg_stroke, make_color(cfg.seg_r, cfg.seg_g, cfg.seg_b, 0.85f),
                      bar_count, line_buf, commands);
    }

    // ---- 买卖点：买/卖各一条 Dot 序列 + 逐点类型文字 ----
    if (cfg.draw_bsp && !res.bsp_list.empty()) {
        line_buf.emplace_back((size_t)bar_count, nan);   // buy_y
        line_buf.emplace_back((size_t)bar_count, nan);   // sell_y
        std::vector<float>& buy_y = line_buf[line_buf.size() - 2];
        std::vector<float>& sell_y = line_buf[line_buf.size() - 1];
        for (const auto& bsp : res.bsp_list) {
            if (bsp.klu_idx < 0 || bsp.klu_idx >= bar_count) continue;
            if (bsp.is_buy) buy_y[(size_t)bsp.klu_idx] = bsp.price * 0.998f;
            else sell_y[(size_t)bsp.klu_idx] = bsp.price * 1.002f;
        }
        auto push_dot = [&](const std::vector<float>& y, const D2D1_COLOR_F& color) {
            drawcmd::DrawCommand dot;
            dot.prim = drawcmd::Prim::Dot;
            dot.pane = 0;
            dot.z = drawcmd::Z_OVERLAY;
            dot.values.y1 = y.data();
            dot.values.count = (int)y.size();
            dot.style.color = color;
            dot.style.radius = 3.0f;
            commands.push_back(dot);
        };
        push_dot(buy_y, buy_color);
        push_dot(sell_y, sell_color);

        // 类型文字（逐点）
        for (const auto& bsp : res.bsp_list) {
            if (bsp.klu_idx < 0 || bsp.klu_idx >= bar_count) continue;
            const D2D1_COLOR_F color = bsp.is_buy ? buy_color : sell_color;
            const float x = view.IndexToX((float)bsp.klu_idx) - 6.f;
            float y = view.PriceToY(bsp.price);
            y += bsp.is_buy ? 6.f : -18.f;
            text_pool.push_back(utf8_to_wide(bsp.type));
            drawcmd::DrawCommand cmd;
            cmd.prim = drawcmd::Prim::Text;
            cmd.z = drawcmd::Z_OVERLAY;
            cmd.text = text_pool.back().c_str();
            cmd.text_x = x;
            cmd.text_y = y;
            cmd.style.color = color;
            commands.push_back(cmd);
        }
    }
}

}  // namespace chan
