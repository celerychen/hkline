# -*- coding: utf-8 -*-
"""对比 golden.json 与 cpp_out.json 的笔/合并K线"""
import json
import os

here = os.path.dirname(os.path.abspath(__file__))


def close_val(a, b):
    # float32 与 double 的固有精度差：相对容差（判定逻辑不受影响）
    tol = max(1e-3, abs(a) * 1e-5)
    return abs(a - b) <= tol


with open(os.path.join(here, "golden.json"), encoding="utf-8") as f:
    g = json.load(f)
with open(os.path.join(here, "cpp_out.json"), encoding="utf-8") as f:
    c = json.load(f)

for key in ("klc", "bi", "seg", "segseg", "zs", "segzs", "bsp", "segbsp"):
    ga = g.get(key, [])
    ca = c.get(key, [])
    print("[%s] golden=%d cpp=%d" % (key, len(ga), len(ca)))
    if not ga and not ca:
        continue
    n = min(len(ga), len(ca))
    diff = -1
    for i in range(n):
        a, b = ga[i], ca[i]
        if key == "klc":
            same = (a["dir"] == b["dir"] and a["fx"] == b["fx"]
                    and close_val(a["low"], b["low"]) and close_val(a["high"], b["high"]))
        elif key == "bi":
            same = (a["dir"] == b["dir"] and a["begin_klc"] == b["begin_klc"]
                    and a["end_klc"] == b["end_klc"] and a["is_sure"] == b["is_sure"])
        elif key in ("seg", "segseg"):
            same = (a["dir"] == b["dir"] and a["start_bi"] == b["start_bi"]
                    and a["end_bi"] == b["end_bi"] and a["is_sure"] == b["is_sure"])
        elif key in ("zs", "segzs"):
            same = (a["begin_bi"] == b["begin_bi"] and a["end_bi"] == b["end_bi"]
                    and close_val(a["low"], b["low"]) and close_val(a["high"], b["high"]))
        else:
            same = (a["bi_idx"] == b["bi_idx"] and a["is_buy"] == b["is_buy"]
                    and a["type"] == b["type"] and a["klu_idx"] == b["klu_idx"]
                    and close_val(a.get("price", 0), b.get("price", 0)))
        if not same:
            diff = i
            break
    if diff < 0 and len(ga) == len(ca):
        print("  ALL SAME (%d)" % n)
    else:
        print("  first diff at idx", diff)
        if diff >= 0:
            for j in range(max(0, diff - 2), min(n, diff + 3)):
                print("   g[%d]" % j, ga[j])
                print("   c[%d]" % j, ca[j])
