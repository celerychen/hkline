#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""把 cost_dump.exe 导出的 JSON 画成可视图：4 个截止日各一个小图（左价格线 + 右筹码条），
用来肉眼核对「分布是否还稀疏」和「是否随日期迁移」。纯 SVG，自包含，无外部依赖。"""
import json
import os
import sys

BG      = "#0c1222"
PANEL   = "#131b2e"
GRID    = "#24334f"
TEXT    = "#c8cdd7"
DIM     = "#8a93a6"
CYAN    = "#28dcdc"
GOLD    = "#ffc828"
BLUE    = "#5aa0ff"

W, H = 560, 340
ML, MT, MB, MR = 48, 34, 30, 10
PLOT_X0, PLOT_X1 = ML, W - MR
PLOT_Y0, PLOT_Y1 = MT, H - MB
CHIP_W = 150                       # 右侧筹码条区域宽度
LINE_X1 = PLOT_X1 - CHIP_W - 10    # 价格线右界
CHIP_X0 = PLOT_X1 - CHIP_W


def esc(s):
    return (s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;"))


def render_case(case, price_pts):
    as_of = case["as_of"]
    rows = case["rows"]
    closes = [p for (i, p) in price_pts if i <= as_of]
    idxs = [i for (i, p) in price_pts if i <= as_of]
    if not closes:
        return ""

    lo = min([case["minP"]] + closes)
    hi = max([case["maxP"]] + closes)
    pad = (hi - lo) * 0.04 + 0.02
    lo -= pad
    hi += pad

    def my(p):
        return PLOT_Y1 - (p - lo) / (hi - lo) * (PLOT_Y1 - PLOT_Y0)

    def mx(i):
        if idxs[-1] <= 0:
            return PLOT_X0
        return PLOT_X0 + (i / idxs[-1]) * (LINE_X1 - PLOT_X0)

    out = []

    # 面板 + 边框
    out.append(f'<rect x="0" y="0" width="{W}" height="{H}" fill="{PANEL}" rx="6"/>')
    out.append(f'<rect x="{CHIP_X0}" y="{PLOT_Y0}" width="{CHIP_W}" height="{PLOT_Y1 - PLOT_Y0}" '
               f'fill="#0e1526" stroke="{GRID}"/>')

    # 价格网格 + 标签
    for k in range(6):
        p = lo + (hi - lo) * k / 5.0
        y = my(p)
        out.append(f'<line x1="{PLOT_X0}" y1="{y:.1f}" x2="{PLOT_X1}" y2="{y:.1f}" '
                   f'stroke="{GRID}" stroke-dasharray="2 3" stroke-width="0.8"/>')
        out.append(f'<text x="{PLOT_X0 - 5}" y="{y + 3.5:.1f}" fill="{DIM}" font-size="9" '
                   f'text-anchor="end">{p:.1f}</text>')

    # 价格线（截止到 as_of）
    pts = " ".join(f"{mx(i):.1f},{my(p):.1f}" for i, p in zip(idxs, closes))
    out.append(f'<polyline points="{pts}" fill="none" stroke="{BLUE}" stroke-width="1.1"/>')

    # 筹码条：上下边界取相邻行中点，与 kline.exe 新绘制逻辑一致（严丝合缝）
    nrows = len(rows)
    peak = max(d for (_, d) in rows) or 1.0
    for ri, (p, d) in enumerate(rows):
        w = d / peak * CHIP_W
        if w < 0.4:
            continue
        if nrows > 1:
            p_top = (p + rows[ri + 1][0]) * 0.5 if ri + 1 < nrows else p + (p - rows[ri - 1][0]) * 0.5
            p_bot = (p + rows[ri - 1][0]) * 0.5 if ri - 1 >= 0 else p - (rows[ri + 1][0] - p) * 0.5
        else:
            p_top = p_bot = p
        ya, yb = my(p_top), my(p_bot)
        if ya > yb:
            ya, yb = yb, ya
        ya -= 0.3
        yb += 0.3
        if yb - ya < 0.9:
            yb = ya + 0.9
        out.append(f'<rect x="{CHIP_X0}" y="{ya:.2f}" width="{w:.2f}" height="{yb - ya:.2f}" '
                   f'fill="{CYAN}" fill-opacity="0.85"/>')

    # 截止日收盘价（金虚线）+ 均成（金实线）
    yc = my(case["close"])
    out.append(f'<line x1="{PLOT_X0}" y1="{yc:.1f}" x2="{PLOT_X1}" y2="{yc:.1f}" '
               f'stroke="{GOLD}" stroke-width="0.9" stroke-dasharray="4 3" stroke-opacity="0.9"/>')
    ya_avg = my(case["avg"])
    out.append(f'<line x1="{CHIP_X0}" y1="{ya_avg:.1f}" x2="{PLOT_X1}" y2="{ya_avg:.1f}" '
               f'stroke="{GOLD}" stroke-width="1.1" stroke-opacity="0.75"/>')

    # 标题 + 统计
    out.append(f'<text x="{PLOT_X0}" y="16" fill="{GOLD}" font-size="12" font-weight="600">'
               f'{esc(case["date"])}  <tspan fill="{DIM}" font-size="10">as_of={as_of}</tspan></text>')
    out.append(f'<text x="{PLOT_X0}" y="29" fill="{DIM}" font-size="9.5">'
               f'收盘 {case["close"]:.2f}   均成 {case["avg"]:.2f}   获利 {case["winner"]*100:.1f}%   '
               f'90% {case["c5"]:.2f}~{case["c95"]:.2f}   显示 {case["minP"]:.2f}~{case["maxP"]:.2f}</text>')
    out.append(f'<text x="{CHIP_X0 + CHIP_W / 2}" y="{H - 12}" fill="{DIM}" font-size="9" '
               f'text-anchor="middle">筹码分布（{len(rows)} 行）</text>')
    out.append(f'<text x="{PLOT_X0}" y="{H - 12}" fill="{DIM}" font-size="9">收盘价（截至该日）</text>')
    return f'<svg viewBox="0 0 {W} {H}" width="{W}" height="{H}">' + "".join(out) + "</svg>"


def render_big(case, price_pts, ylo, yhi, note):
    """按 kline.exe 默认视图的价格轴（最后 120 根 high/low）渲染一张大图，
    筹码条按该轴裁剪 —— 这才是用户实际看到的样子。"""
    W2, H2 = 900, 660
    ML2, MT2, MB2, MR2 = 62, 46, 34, 10
    X0, X1 = ML2, W2 - MR2
    Y0, Y1 = MT2, H2 - MB2
    CHIP_W2 = 300
    CHIP_X0B = X1 - CHIP_W2
    LINE_X1B = CHIP_X0B - 12

    pad = (yhi - ylo) * 0.06
    lo, hi = ylo - pad, yhi + pad

    def my(p):
        return Y1 - (p - lo) / (hi - lo) * (Y1 - Y0)

    as_of = case["as_of"]
    tail = [(i, p) for (i, p) in price_pts if as_of - 400 <= i <= as_of]
    idx_lo = tail[0][0] if tail else 0
    idx_hi = tail[-1][0] if tail else 1

    def mx(i):
        span = max(1, idx_hi - idx_lo)
        return X0 + (i - idx_lo) / span * (LINE_X1B - X0)

    o = []
    o.append(f'<rect x="0" y="0" width="{W2}" height="{H2}" fill="{PANEL}" rx="6"/>')
    o.append(f'<rect x="{CHIP_X0B}" y="{Y0}" width="{CHIP_W2}" height="{Y1 - Y0}" fill="#0e1526" stroke="{GRID}"/>')

    for k in range(9):
        p = lo + (hi - lo) * k / 8.0
        y = my(p)
        o.append(f'<line x1="{X0}" y1="{y:.1f}" x2="{X1}" y2="{y:.1f}" stroke="{GRID}" '
                 f'stroke-dasharray="2 3" stroke-width="0.8"/>')
        o.append(f'<text x="{X0 - 6}" y="{y + 3.5:.1f}" fill="{DIM}" font-size="11" '
                 f'text-anchor="end">{p:.2f}</text>')

    if tail:
        pts = " ".join(f"{mx(i):.1f},{my(p):.1f}" for i, p in tail)
        o.append(f'<polyline points="{pts}" fill="none" stroke="{BLUE}" stroke-width="1.4"/>')

    rows = case["rows"]
    nrows = len(rows)
    peak = max(d for (_, d) in rows) or 1.0
    drawn = 0
    for ri, (p, d) in enumerate(rows):
        w = d / peak * CHIP_W2
        if w < 0.4:
            continue
        # 上下边界取相邻行中点（row_price 非严格等距，单一步长会露缝）
        if nrows > 1:
            p_top = (p + rows[ri + 1][0]) * 0.5 if ri + 1 < nrows else p + (p - rows[ri - 1][0]) * 0.5
            p_bot = (p + rows[ri - 1][0]) * 0.5 if ri - 1 >= 0 else p - (rows[ri + 1][0] - p) * 0.5
        else:
            p_top = p_bot = p
        ya, yb = my(p_top), my(p_bot)
        if ya > yb:
            ya, yb = yb, ya
        ya -= 0.3
        yb += 0.3
        if yb < Y0 or ya > Y1:            # 完全在轴外 → 裁掉（对齐 MakeClip 行为）
            continue
        ya = max(ya, Y0); yb = min(yb, Y1)
        if yb - ya < 0.9:
            yb = ya + 0.9
        o.append(f'<rect x="{CHIP_X0B}" y="{ya:.2f}" width="{w:.2f}" height="{yb - ya:.2f}" '
                 f'fill="{CYAN}" fill-opacity="0.88"/>')
        drawn += 1

    yc = my(case["close"])
    if Y0 <= yc <= Y1:
        o.append(f'<line x1="{X0}" y1="{yc:.1f}" x2="{X1}" y2="{yc:.1f}" stroke="{GOLD}" '
                 f'stroke-width="1" stroke-dasharray="5 3"/>')
    yavg = my(case["avg"])
    if Y0 <= yavg <= Y1:
        o.append(f'<line x1="{CHIP_X0B}" y1="{yavg:.1f}" x2="{X1}" y2="{yavg:.1f}" stroke="{GOLD}" '
                 f'stroke-width="1.4" stroke-opacity="0.8"/>')

    o.append(f'<text x="{X0}" y="22" fill="{GOLD}" font-size="15" font-weight="600">'
             f'kline.exe 默认视图 · {esc(case["date"])}（as_of={as_of}）</text>')
    o.append(f'<text x="{X0}" y="40" fill="{DIM}" font-size="12">'
             f'价格轴取最后 120 根 high/low = {ylo:.2f}~{yhi:.2f}（与 RecalcPriceRange 同口径）；'
             f'筹码条按此轴裁剪，可见 {drawn} 行 · 收盘 {case["close"]:.2f} · 均成 {case["avg"]:.2f} · '
             f'获利 {case["winner"]*100:.1f}%</text>')
    o.append(f'<text x="{X0}" y="{H2 - 14}" fill="{DIM}" font-size="11">{esc(note)}</text>')
    return f'<svg viewBox="0 0 {W2} {H2}" width="{W2}" height="{H2}">' + "".join(o) + "</svg>"


def main():
    json_path = sys.argv[1] if len(sys.argv) > 1 else "build/out/cost_dump.json"
    out_path = sys.argv[2] if len(sys.argv) > 2 else "build/out/cost_view.html"
    with open(json_path, "r", encoding="utf-8") as fp:
        data = json.load(fp)

    price_pts = data["price"]
    cases = data["cases"]
    svgs = [render_case(c, price_pts) for c in cases]

    grid = "".join(f'<div class="cell">{s}</div>' for s in svgs)
    html = f"""<!DOCTYPE html>
<html lang="zh-CN"><head><meta charset="utf-8">
<title>CYQ 筹码分布可视化核对</title>
<style>
  :root {{ color-scheme: dark; }}
  body {{ margin:0; padding:24px; background:{BG}; color:{TEXT};
         font-family:"Microsoft YaHei","Segoe UI",system-ui,sans-serif; }}
  h1 {{ font-size:17px; margin:0 0 4px; color:{GOLD}; font-weight:600; }}
  .sub {{ font-size:12px; color:{DIM}; margin-bottom:18px; line-height:1.7; }}
  .sub b {{ color:{CYAN}; font-weight:600; }}
  .grid {{ display:grid; grid-template-columns:repeat(2, {W}px); gap:14px; }}
  .cell {{ border:1px solid {GRID}; border-radius:8px; overflow:hidden; }}
</style></head><body>
<h1>CYQ 筹码分布 —— 真实数据可视化核对（sh600000，{data["bars"]} 根日线）</h1>
<div class="sub">
  每格：左侧蓝线为该截止日之前的收盘价走势，右侧青色条为筹码分布，共用同一价格轴（与 kline.exe 面板同构）。<br>
  核对重点 ①<b>是否稀疏</b>：条与条应无缝拼接、主体连续；②<b>是否随日期迁移</b>：2008 年应在 23~57 元，2026 年应落到 6.5~18.9 元。
</div>
<div class="grid">{grid}</div>
</body></html>"""

    os.makedirs(os.path.dirname(out_path) or ".", exist_ok=True)
    with open(out_path, "w", encoding="utf-8") as fp:
        fp.write(html)
    print(f"[OK] {out_path}")

    # 追加：按 kline.exe 默认价格轴渲染的大图（用的是与 App 完全相同的采样参数）
    vis_case = data.get("vis_case", cases[0])
    ylo, yhi = data.get("vis120", [vis_case["minP"], vis_case["maxP"]])
    big = f"""<!DOCTYPE html>
<html lang="zh-CN"><head><meta charset="utf-8"><title>CYQ 默认视图核对</title>
<style>
  :root {{ color-scheme: dark; }}
  body {{ margin:0; padding:20px; background:{BG}; color:{TEXT};
         font-family:"Microsoft YaHei","Segoe UI",system-ui,sans-serif; }}
  .cell {{ border:1px solid {GRID}; border-radius:8px; overflow:hidden; width:{900}px; }}
</style></head><body>
<div class="cell">{render_big(vis_case, price_pts, ylo, yhi,
   "采样区间 = 筹码有效支撑 ∩ 可见价格轴；每行≈1 个价格桶（1 分钱），条高按相邻行中点无缝拼接。")}</div>
</body></html>"""
    big_path = out_path.replace("cost_view", "cost_big")
    with open(big_path, "w", encoding="utf-8") as fp:
        fp.write(big)
    print(f"[OK] {big_path}")


if __name__ == "__main__":
    main()
