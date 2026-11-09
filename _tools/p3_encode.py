# -*- coding: utf-8 -*-
"""P3：把各文件里自实现的 MultiByteToWideChar helper 替换为 plat::Utf8ToWide / GbkToWide 转发。"""
import os
import re

ROOT = r"C:\new_tdx64_reversed\src"

# (文件, 目标 plat 函数)  —— helper 名保持，体改为转发
TARGETS = [
    ("Painter.cpp", "Utf8ToWide"),
    ("InputController.cpp", "Utf8ToWide"),
    ("IndicatorCatalog.cpp", "Utf8ToWide"),
    ("formula_host/FormulaHost.cpp", "Utf8ToWide"),
    ("FormulaManager.cpp", "Utf8ToWide"),
    ("chan/chan_render.cpp", "Utf8ToWide"),
]

FUNC_RE = re.compile(
    r'static\s+(?:std::wstring|std::wstring)\s+(\w+)\s*\(([^)]*)\)\s*\{([^{}]*MultiByteToWideChar[^{}]*)\}',
    re.S)


def var_name(param: str) -> str:
    # "const std::string& text" -> "text"; "const char* s" -> "s"
    p = param.strip()
    m = re.search(r'(\w+)\s*$', p)
    return m.group(1) if m else "s"


def main():
    for rel, plat_fn in TARGETS:
        path = os.path.join(ROOT, rel)
        if not os.path.exists(path):
            print("SKIP", rel)
            continue
        s = open(path, encoding="utf-8", newline="").read()
        orig = s

        def rep(m):
            name, params, _body = m.group(1), m.group(2), m.group(3)
            v = var_name(params)
            return f'static std::wstring {name}({params}) {{ return plat::{plat_fn}({v}); }}'

        s = FUNC_RE.sub(rep, s)
        if s != orig:
            # 确保 include platform/fs_util.h
            inc = '#include "platform/fs_util.h"'
            if inc not in s:
                i = s.find("\n#include")
                nl = s.find("\n", i + 1) if i >= 0 else -1
                if nl >= 0:
                    s = s[:nl + 1] + inc + "\n" + s[nl + 1:]
                else:
                    s = inc + "\n" + s
            open(path, "w", encoding="utf-8", newline="").write(s)
            print("UPDATED", rel)
        else:
            print("nochange", rel)


if __name__ == "__main__":
    main()
