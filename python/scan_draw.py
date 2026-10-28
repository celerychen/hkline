# -*- coding: utf-8 -*-
"""静态取证：在 new_tdx64 下按 K线/绘图/渲染API/缩放/指标 五类特征给 PE 模块打分。
只读二进制提取字符串，不做反编译。"""
import os, re, sys

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

SRC = r"C:\new_tdx64"
EXTS = (".dll", ".exe")

# 英文关键词：在 ASCII 字符串里统计
G_ASCII = {
    "kline":  ["kline", "candle", "kbar"],
    "draw":   ["drawkline", "drawline", "drawbar", "drawcandle", "drawchart",
               "paint", "render", "redraw", "invalidate", "repaint"],
    "render": ["gdiplus", "gdi32", "d2d1", "direct2d", "d3d11", "opengl32",
               "ddraw", "bitblt", "stretchblt", "createcompatibledc",
               "setpixel", "polyline", "movetoex", "lineto"],
    "zoom":   ["zoom", "scale", "wheel", "magnify"],
    "indicator": ["macd", "kdj", "rsi", "boll", "obv", "cci", "indicator"],
}
# 中文关键词：在 UTF-16 文本里统计
G_CJK = {
    "kline":  ["K线", "蜡烛"],
    "draw":   ["绘制", "绘图", "画线", "重绘", "刷新", "分时图", "主图", "副图"],
    "zoom":   ["缩放", "放大", "缩小"],
    "indicator": ["指标", "均线", "公式"],
}
WEIGHT = {"kline": 3, "draw": 2, "render": 2, "zoom": 1, "indicator": 1}

ASCII_RE = re.compile(rb"[\x20-\x7e]{4,}")


def read_texts(data):
    asciis = ASCII_RE.findall(data)
    atext = "\n".join(s.decode("ascii", "ignore") for s in asciis)
    try:
        u16 = data.decode("utf-16-le", errors="ignore")
    except Exception:
        u16 = ""
    return atext, u16


def scan(path):
    with open(path, "rb") as fh:
        data = fh.read()
    atext, u16 = read_texts(data)
    alow = atext.lower()
    counts = {}
    for g, kws in G_ASCII.items():
        counts[g] = sum(alow.count(k) for k in kws)
    for g, kws in G_CJK.items():
        counts[g] = counts.get(g, 0) + sum(u16.count(k) for k in kws)
    score = sum(counts.get(g, 0) * w for g, w in WEIGHT.items())
    return score, counts, atext, u16


def detail(atext, u16):
    out, seen = [], set()
    for kws in G_ASCII.values():
        for k in kws:
            for line in atext.split("\n"):
                if k in line.lower():
                    h = line.strip()[:120]
                    if h and h not in seen:
                        seen.add(h); out.append(h)
                    break
    for kws in G_CJK.values():
        for k in kws:
            i = 0
            while True:
                i = u16.find(k, i)
                if i < 0:
                    break
                h = u16[max(0, i - 25): i + 35].replace("\n", " ").replace("\x00", " ").strip()
                if h and h not in seen:
                    seen.add(h); out.append(h)
                i += len(k)
                if len(out) > 40:
                    break
    return out[:18]


def main():
    files = []
    for root, _dirs, names in os.walk(SRC):
        for n in names:
            if n.lower().endswith(EXTS):
                files.append(os.path.join(root, n))

    rows = []
    for f in files:
        try:
            score, counts, atext, u16 = scan(f)
            rows.append((score, counts, f, atext, u16))
        except Exception as e:
            print(f"[skip] {f}: {e}", file=sys.stderr)
    rows.sort(key=lambda r: -r[0])

    print(f"扫描到 {len(files)} 个 PE 模块，按绘图特征加权排序：\n")
    print(f"{'score':>5} | {'kline':>5} {'draw':>4} {'render':>6} {'zoom':>4} {'ind':>3} | module")
    print("-" * 78)
    for score, c, f, _, _ in rows[:25]:
        rel = os.path.relpath(f, SRC)
        print(f"{score:5d} | {c.get('kline',0):5d} {c.get('draw',0):4d} "
              f"{c.get('render',0):6d} {c.get('zoom',0):4d} {c.get('indicator',0):3d} | {rel}")

    print("\n=== TOP 5 命中样例（用于人工确认是真绘图还是仅引用）===")
    for score, c, f, atext, u16 in rows[:5]:
        print(f"\n--- {os.path.relpath(f, SRC)}  score={score}  {c} ---")
        for h in detail(atext, u16):
            print("   ", h)


if __name__ == "__main__":
    main()
