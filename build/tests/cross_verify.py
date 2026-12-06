#!/usr/bin/env python
# -*- coding: utf-8 -*-
# cross_verify.py —— 独立复现 C++ indicator::cross（减法+取2位小数+严格<0/>0）
# 验证：金叉/死叉计数、是否交替、抽查首个金叉的 DIF-DEA 值。
import struct, json, math, bisect, sys

CODE = sys.argv[1] if len(sys.argv) > 1 else "sh600000"
DAY  = sys.argv[2] if len(sys.argv) > 2 else r"C:\new_tdx64\vipdoc\sh\lday\sh600000.day"
ADJ  = sys.argv[3] if len(sys.argv) > 3 else r"database\adjust_factors.json"

def read_day(path):
    data = open(path, "rb").read()
    rows = []
    for i in range(len(data) // 32):
        date, o, h, l, c, *_ = struct.unpack_from("<IIIIIfII", data, i * 32)
        rows.append((date, o / 100.0, c / 100.0))
    rows.sort()
    return rows

d = json.load(open(ADJ, encoding="utf-8"))["stocks"][CODE]["factors"]
fdates = [int(x["date"].replace("-", "")) for x in d]
fbacks = [float(x["back"]) for x in d]
def back_at(date):
    i = bisect.bisect_right(fdates, date) - 1
    return fbacks[i] if i >= 0 else 1.0

rows = read_day(DAY)
closes = [c * back_at(t) for (t, o, c) in rows]      # 后复权收盘
n = len(closes)

kf, ks, kd = 2/13, 2/27, 2/10                          # 与 CalcMACD 一致
ef = es = closes[0]; dea = 0.0
dif, deaL = [], []
for i, px in enumerate(closes):
    if i > 0:
        ef = px*kf + ef*(1-kf); es = px*ks + es*(1-ks)
    dv = ef - es
    dea = dv*kd + dea*(1-kd)
    dif.append(dv); deaL.append(dea)

def r2(x):                                             # 取 2 位小数（banker 无关，用 round-half-away 近似 C++ std::round）
    return math.floor(x * 100 + 0.5) / 100 if x >= 0 else math.ceil(x * 100 - 0.5) / 100

def cross(a, b, i):                                    # a 上穿 b：d=a-b，round2，严格 <0 → >0
    if i == 0: return False
    prev = r2(a[i-1] - b[i-1]); curr = r2(a[i] - b[i])
    return prev < 0.0 and curr > 0.0

golden, death, events = 0, 0, []
for i in range(1, n):
    g = cross(dif, deaL, i); s = cross(deaL, dif, i)
    if g: golden += 1; events.append((i, "G"))
    if s: death += 1; events.append((i, "S"))

adjacent_same = sum(1 for k in range(1, len(events)) if events[k][1] == events[k-1][1])
print(f"code={CODE} bars={n}  金叉={golden} 死叉={death}")
print(f"相邻同类(非交替)次数={adjacent_same}  (0=严格交替；>0 说明有 dif-dea 穿过 0.00 带被跳过)")

print("前 3 个金叉：i date DIF[前]-DEA[前] DIF[今]-DEA[今]（round2 后应 <0 → >0）")
cnt = 0
for (i, kind) in events:
    if kind != "G" or cnt >= 3: continue
    print(f"  bar{i} {rows[i][0]}  prev={r2(dif[i-1]-deaL[i-1]):+.2f}  curr={r2(dif[i]-deaL[i]):+.2f}")
    cnt += 1
