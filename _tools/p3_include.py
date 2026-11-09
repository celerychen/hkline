# -*- coding: utf-8 -*-
import os

files = ["IndicatorCatalog.cpp", "formula_host/FormulaHost.cpp", "FormulaManager.cpp"]
root = r"C:\new_tdx64_reversed\src"
inc = '#include "platform/fs_util.h"'

for rel in files:
    p = os.path.join(root, rel)
    s = open(p, encoding="utf-8", newline="").read()
    if inc in s:
        print("has", rel)
        continue
    i = s.find("\n#include")
    nl = s.find("\n", i + 1) if i >= 0 else -1
    if nl >= 0:
        s = s[:nl + 1] + inc + "\n" + s[nl + 1:]
    else:
        s = inc + "\n" + s
    open(p, "w", encoding="utf-8", newline="").write(s)
    print("added", rel)
