# -*- coding: utf-8 -*-
"""在 DLL 里搜"涨停/金色/STICKLINE"等线索，判断涨停特殊色是引擎内置还是公式层"""
import sys
try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

DLLS = [r"C:\new_tdx64\TDXCtrlMore100_x64.dll", r"C:\new_tdx64\TCalc64.dll"]

PATTERNS = {
    "utf16:涨停": "涨停".encode("utf-16-le"),
    "utf16:跌停": "跌停".encode("utf-16-le"),
    "utf16:金色": "金色".encode("utf-16-le"),
    "utf16:涨停价": "涨停价".encode("utf-16-le"),
    "gbk:涨停": "涨停".encode("gbk"),
    "gbk:跌停": "跌停".encode("gbk"),
    "ascii:COLORGOLD": b"COLORGOLD",
    "ascii:COLORRED": b"COLORRED",
    "ascii:STICKLINE": b"STICKLINE",
    "ascii:LIMITUP": b"LIMITUP",
    "ascii:ZT": b"ZT",
    "ascii:GOLD": b"GOLD",
}

for dll in DLLS:
    try:
        data = open(dll, "rb").read()
    except Exception as e:
        print(f"skip {dll}: {e}")
        continue
    print(f"===== {dll}  ({len(data)} bytes) =====")
    for name, pat in PATTERNS.items():
        cnt = data.count(pat)
        if cnt == 0:
            continue
        # 取第一处上下文，尽量解码成可读
        i = data.find(pat)
        ctx = data[max(0, i - 60): i + 100]
        readable = "".join(chr(b) if 32 <= b < 127 else "." for b in ctx)
        print(f"  {name}: {cnt} hits  @0x{i:x}")
        print(f"      ascii-ctx: {readable}")
        # 尝试 UTF-16 解码上下文
        try:
            u = ctx.decode("utf-16-le", errors="ignore").replace("\x00", "")
            u = "".join(c for c in u if 32 <= ord(c) < 0x10000)
            if u.strip():
                print(f"      utf16-ctx: {u[:80]}")
        except Exception:
            pass
    print()
