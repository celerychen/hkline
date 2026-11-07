# -*- coding: utf-8 -*-
"""生成"日线→周/月/季/年线"聚合基准（纯 Python 复刻 kline_agg.py 口径），
并内置 kline_agg.py 的边界自测用例。输出 agg_golden.json 供 C++ 对拍。
"""
import json
import os
from datetime import date, timedelta

DATA_CSV = r"C:\new_tdx64_reversed\data\sh000001_daily.csv"
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "agg_golden.json")


def week_key(d):
    # ISO 周（周一~周日）：返回该周周一的日期
    return d - timedelta(days=d.weekday())  # date.weekday(): Mon=0


def month_key(d):
    return (d.year, d.month)


def quarter_key(d):
    return (d.year, (d.month - 1) // 3)


def year_key(d):
    return (d.year,)


def load_daily():
    rows = []
    with open(DATA_CSV, "r", encoding="utf-8-sig") as f:
        f.readline()
        for line in f:
            p = line.strip().split(",")
            if len(p) < 6:
                continue
            y, m, d = int(p[0][0:4]), int(p[0][5:7]), int(p[0][8:10])
            rows.append({
                "date": date(y, m, d),
                "open": float(p[2]), "high": float(p[3]),
                "low": float(p[4]), "close": float(p[5]),
                "volume": float(p[7]) if len(p) > 7 else 0.0,
                "amount": float(p[8]) if len(p) > 8 else 0.0,
            })
    rows.sort(key=lambda r: r["date"])
    return rows


def aggregate(rows, key_fn):
    out = []
    i = 0
    n = len(rows)
    while i < n:
        k = key_fn(rows[i]["date"])
        bar = {
            "date": rows[i]["date"].strftime("%Y-%m-%d"),
            "open": rows[i]["open"], "high": rows[i]["high"],
            "low": rows[i]["low"], "close": rows[i]["close"],
            "volume": rows[i]["volume"], "amount": rows[i]["amount"],
        }
        j = i + 1
        while j < n and key_fn(rows[j]["date"]) == k:
            bar["high"] = max(bar["high"], rows[j]["high"])
            bar["low"] = min(bar["low"], rows[j]["low"])
            bar["close"] = rows[j]["close"]
            bar["volume"] += rows[j]["volume"]
            bar["amount"] += rows[j]["amount"]
            bar["date"] = rows[j]["date"].strftime("%Y-%m-%d")   # 标签=组内最后交易日
            j += 1
        out.append(bar)
        i = j
    return out


def self_test():
    """对齐 kline_agg.py 的自测：正常周/周五假期/连续停牌/整周停牌"""
    base = {"open": 10.0, "high": 10.5, "low": 9.5, "close": 10.2, "volume": 1000, "amount": 0.0}
    rows = []

    def add(day_str):
        r = dict(base)
        y, m, d = int(day_str[0:4]), int(day_str[5:7]), int(day_str[8:10])
        r["date"] = date(y, m, d)
        rows.append(r)

    for s in ["2026-08-03", "2026-08-04", "2026-08-05", "2026-08-06", "2026-08-07"]:
        add(s)
    for s in ["2026-08-10", "2026-08-11", "2026-08-12", "2026-08-13"]:
        add(s)
    for s in ["2026-08-17", "2026-08-18"]:
        add(s)
    for s in ["2026-08-31", "2026-09-01", "2026-09-02", "2026-09-03", "2026-09-04"]:
        add(s)

    wk = aggregate(rows, week_key)
    labels = [b["date"] for b in wk]
    expect = ["2026-08-07", "2026-08-13", "2026-08-18", "2026-09-04"]
    assert labels == expect, "周线标签不符: %s" % labels
    assert len(wk) == 4, "应跳过整周停牌，得到 %d" % len(wk)
    print("[self-test] OK:", labels)


def main():
    self_test()
    rows = load_daily()
    out = {}
    out["day"] = [{
        "date": b["date"].strftime("%Y-%m-%d"), "open": b["open"], "high": b["high"],
        "low": b["low"], "close": b["close"], "volume": b["volume"], "amount": b["amount"],
    } for b in rows]
    for name, fn in [("week", week_key), ("month", month_key),
                     ("quarter", quarter_key), ("year", year_key)]:
        out[name] = aggregate(rows, fn)
    with open(OUT, "w", encoding="utf-8") as f:
        json.dump(out, f, ensure_ascii=False)
    print("wrote", OUT)
    print("counts: day=%d week=%d month=%d quarter=%d year=%d" % (
        len(out["day"]), len(out["week"]), len(out["month"]), len(out["quarter"]), len(out["year"])))


if __name__ == "__main__":
    main()
