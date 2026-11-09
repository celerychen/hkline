# -*- coding: utf-8 -*-
"""P0 补漏：formula/DrawFunctions.h"""
import os

p = os.path.join(r"C:\new_tdx64_reversed\src", "formula", "DrawFunctions.h")
s = open(p, encoding="utf-8", newline="").read()
s = s.replace("D2D1_COLOR_F", "plat::Color").replace("D2D1_POINT_2F", "plat::Point")
inc = '#include "platform/Types.h"'
if inc not in s:
    i = s.find("\n#include")
    nl = s.find("\n", i + 1) if i >= 0 else -1
    if nl >= 0:
        s = s[:nl + 1] + inc + "\n" + s[nl + 1:]
    else:
        s = inc + "\n" + s
open(p, "w", encoding="utf-8", newline="").write(s)
print("DrawFunctions.h updated")
