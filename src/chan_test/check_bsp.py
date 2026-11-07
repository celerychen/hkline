# -*- coding: utf-8 -*-
"""核对 bsp 的 klu_idx 是否 = 对应笔的 end_klu"""
import json, os
here = os.path.dirname(os.path.abspath(__file__))
g = json.load(open(os.path.join(here, "golden.json"), encoding="utf-8"))
bi_by = {b["idx"]: b for b in g["bi"]}
print("total bi", len(g["bi"]), "bsp", len(g["bsp"]))
bad = 0
for bsp in g["bsp"]:
    bi = bi_by.get(bsp["bi_idx"])
    if bi is None:
        print("no bi for", bsp); continue
    ok = (bsp["klu_idx"] == bi["end_klu"])
    if not ok:
        bad += 1
        print("MISMATCH bi=%d type=%-4s buy=%s klu=%d bi.end_klu=%d bi.end_val=%s" % (
            bsp["bi_idx"], bsp["type"], bsp["is_buy"], bsp["klu_idx"], bi["end_klu"], bi["end_val"]))
print("mismatch count:", bad)
print("--- first 12 bsp ---")
for bsp in g["bsp"][:12]:
    bi = bi_by[bsp["bi_idx"]]
    print("bi=%-4d %-4s buy=%-5s klu=%d end_klu=%d end_val=%s" % (
        bsp["bi_idx"], bsp["type"], bsp["is_buy"], bsp["klu_idx"], bi["end_klu"], bi["end_val"]))
