# -*- coding: utf-8 -*-
import json, os
from collections import Counter
here = os.path.dirname(os.path.abspath(__file__))
for name in ("golden.json", "cpp_out.json"):
    g = json.load(open(os.path.join(here, name), encoding="utf-8"))
    c = Counter()
    for b in g["bsp"]:
        for t in b["type"].split(","):
            c[t] += 1
    print(name, "bsp type:", dict(c), "total", len(g["bsp"]))
    c2 = Counter()
    for b in g["segbsp"]:
        for t in b["type"].split(","):
            c2[t] += 1
    print(name, "segbsp type:", dict(c2), "total", len(g["segbsp"]))
