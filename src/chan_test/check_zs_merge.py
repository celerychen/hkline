# -*- coding: utf-8 -*-
"""检查相邻中枢：同线段且区间重叠者应被合并（应出现在 sub_zs）"""
import json, os
here = os.path.dirname(os.path.abspath(__file__))
g = json.load(open(os.path.join(here, "golden.json"), encoding="utf-8"))

bi_seg = {}
for seg in g["seg"]:
    for bi in range(seg["start_bi"], seg["end_bi"] + 1):
        bi_seg[bi] = seg["idx"]

zs = g["zs"]
print("zs count", len(zs))
same_seg_pairs = 0
overlap_same_seg = 0
for i in range(len(zs) - 1):
    z1, z2 = zs[i], zs[i + 1]
    s1 = bi_seg.get(z1["begin_bi"])
    s2 = bi_seg.get(z2["begin_bi"])
    overlap = (min(z1["high"], z2["high"]) > max(z1["low"], z2["low"]))
    if s1 == s2:
        same_seg_pairs += 1
        if overlap:
            overlap_same_seg += 1
            print("  CANDIDATE merge: zs%d(bi%d,seg%s) zs%d(bi%d,seg%s) overlap=%s" %
                  (z1["idx"], z1["begin_bi"], s1, z2["idx"], z2["begin_bi"], s2, overlap))
print("adjacent pairs same-seg:", same_seg_pairs, " same-seg & overlap:", overlap_same_seg)
