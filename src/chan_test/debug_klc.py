# -*- coding: utf-8 -*-
import json, os
here = os.path.dirname(os.path.abspath(__file__))
g = json.load(open(os.path.join(here, "golden.json"), encoding="utf-8"))
print("golden klc 636..712:")
for k in g["klc"][636:713]:
    print("  %4d %-8s %-8s low=%.3f high=%.3f cnt=%d" % (k["idx"], k["dir"], k["fx"], k["low"], k["high"], k["klu_cnt"]))
print("golden bi 20..26:")
for b in g["bi"][20:27]:
    print("  ", b)
