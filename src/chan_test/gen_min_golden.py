# -*- coding: utf-8 -*-
"""分钟数据基准：解析 .lc1 + 1分→5/15/30/60分聚合（对齐参考 aggregate_minute 思路）。
输出 min_golden.json 供 C++ 对拍。
"""
import json
import os
import struct

SRC = r"C:\new_tdx64\vipdoc\sh\minline\sh600000.lc1"
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "min_golden.json")


def load():
    data = open(SRC, "rb").read()
    n = len(data) // 32
    bars = []
    for i in range(n):
        date, minute, o, h, l, c, amt, vol, resv = struct.unpack("<HHfffffII", data[i * 32:i * 32 + 32])
        y = date // 2048 + 2004
        mo = date % 2048 // 100
        da = date % 2048 % 100
        hh = minute // 60
        mi = minute % 60
        t = y * 100000000 + mo * 1000000 + da * 10000 + hh * 100 + mi
        bars.append([t, o, h, l, c, vol, amt])
    return bars


def agg(bars, k):
    out = []
    i, n = 0, len(bars)
    while i < n:
        day = bars[i][0] // 10000
        b = list(bars[i])
        cnt, j = 1, i + 1
        while j < n and bars[j][0] // 10000 == day and cnt < k:
            b[2] = max(b[2], bars[j][2])
            b[3] = min(b[3], bars[j][3])
            b[4] = bars[j][4]
            b[5] += bars[j][5]
            b[6] += bars[j][6]
            b[0] = bars[j][0]
            cnt += 1
            j += 1
        out.append(b)
        i = j
    return out


def dump(bars):
    return [{"time": b[0], "open": round(b[1], 4), "high": round(b[2], 4),
             "low": round(b[3], 4), "close": round(b[4], 4),
             "volume": b[5], "amount": b[6]} for b in bars]


def main():
    raw = load()
    out = {"m1": dump(raw), "m5": dump(agg(raw, 5)), "m15": dump(agg(raw, 15)),
           "m30": dump(agg(raw, 30)), "m60": dump(agg(raw, 60))}
    with open(OUT, "w", encoding="utf-8") as f:
        json.dump(out, f, ensure_ascii=False)
    print("wrote", OUT)
    print("counts: 1m=%d 5m=%d 15m=%d 30m=%d 60m=%d" % (
        len(out["m1"]), len(out["m5"]), len(out["m15"]), len(out["m30"]), len(out["m60"])))


if __name__ == "__main__":
    main()
