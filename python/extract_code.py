# -*- coding: utf-8 -*-
"""把 rea decompile 的 raw_*.json 提取为可读的 .c 文件"""
import json, os, sys
try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

OUT = r"C:\new_tdx64_reversed\decompiled"
MAN = os.path.join(OUT, "manifest.txt")

if not os.path.exists(MAN):
    print("manifest 缺失，批量可能还没开始")
    sys.exit(1)

rows = []
for line in open(MAN, encoding="utf-8"):
    line = line.strip()
    if not line:
        continue
    parts = line.split("|", 2)
    if len(parts) != 3:
        continue
    idx, safe, sym = parts
    raw = os.path.join(OUT, f"raw_{idx}.json")
    if not os.path.exists(raw):
        continue
    try:
        d = json.load(open(raw, encoding="utf-8"))
    except Exception as e:
        print(f"[{idx}] parse fail {safe}: {e}")
        continue
    code = d.get("normalized_result")
    if isinstance(code, str) and code.strip():
        fn = os.path.join(OUT, f"{idx}_{safe}.c")
        open(fn, "w", encoding="utf-8").write(code)
        rows.append((idx, safe, len(code)))
    else:
        print(f"[{idx}] no code: {safe}")

print(f"\n已提取 {len(rows)} 个 .c 文件到 {OUT}\n")
print(f"{'idx':>3}  {'function':<46} {'bytes':>8}")
print("-" * 62)
for idx, safe, n in rows:
    print(f"{idx:>3}  {safe:<46} {n:>8}")
