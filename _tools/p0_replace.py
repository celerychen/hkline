# -*- coding: utf-8 -*-
"""P0：把 D2D1_COLOR_F/D2D1_POINT_2F 替换为 plat::Color/plat::Point，并补 platform/Types.h 的 include。
Renderer.h/.cpp 手动处理，不在本批。
"""
import os

ROOT = r"C:\new_tdx64_reversed\src"

FILES = [
    "Painter.cpp", "IndicatorCatalog.cpp", "IndicatorCatalog.h", "AppState.h", "AppState.cpp",
    "DrawCommand.h", "DrawCommand.cpp", "DrawFunctions.h",
    "chan/chan_render.cpp", "chan/chan_render.h",
    "formula_host/FormulaHost.cpp",
]

INC = '#include "platform/Types.h"'

for rel in FILES:
    path = os.path.join(ROOT, rel)
    if not os.path.exists(path):
        print("SKIP (missing):", rel)
        continue
    with open(path, "r", encoding="utf-8", newline="") as f:
        s = f.read()
    orig = s
    s = s.replace("D2D1_COLOR_F", "plat::Color").replace("D2D1_POINT_2F", "plat::Point")
    # 补 include（若尚未包含）
    if INC not in s:
        # 插到第一个 #include 之后
        idx = s.find("\n#include")
        if idx >= 0:
            nl = s.find("\n", idx + 1)
            if nl >= 0:
                s = s[:nl + 1] + INC + "\n" + s[nl + 1:]
        else:
            s = INC + "\n" + s
    if s != orig:
        with open(path, "w", encoding="utf-8", newline="") as f:
            f.write(s)
        print("UPDATED:", rel)
    else:
        print("nochange:", rel)
