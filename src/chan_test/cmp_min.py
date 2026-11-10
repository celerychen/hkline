# -*- coding: utf-8 -*-
"""对比 min_golden.json（Python）与 min_cpp.json（C++）"""
import json
import os

here = os.path.dirname(os.path.abspath(__file__))
g = json.load(open(os.path.join(here, "min_golden.json"), encoding="utf-8"))
c = json.load(open(os.path.join(here, "min_cpp.json"), encoding="utf-8"))


def close_val(a, b):
    return abs(a - b) <= max(1e-3, abs(a) * 1e-6)


for key in ["m1", "m5", "m15", "m30", "m60"]:
    ga, ca = g[key], c[key]
    print("[%s] golden=%d cpp=%d" % (key, len(ga), len(ca)))
    n = min(len(ga), len(ca))
    diff = -1
    for i in range(n):
        a, b = ga[i], ca[i]
        same = (a["time"] == b["time"] and close_val(a["open"], b["open"])
                and close_val(a["high"], b["high"]) and close_val(a["low"], b["low"])
                and close_val(a["close"], b["close"]) and close_val(a["volume"], b["volume"])
                and close_val(a["amount"], b["amount"]))
        if not same:
            diff = i
            break
    if diff < 0 and len(ga) == len(ca):
        print("  ALL SAME (%d)" % n)
    else:
        print("  first diff at", diff)
        for j in range(max(0, diff - 1), min(n, diff + 2)):
            print("   g[%d]" % j, ga[j])
            print("   c[%d]" % j, ca[j])
