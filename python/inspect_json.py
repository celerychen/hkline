# -*- coding: utf-8 -*-
import json, sys
try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

p = r"C:\new_tdx64_reversed\_tools\analyze_more.json"
d = json.load(open(p, encoding="utf-8"))

print("TOP KEYS:", list(d.keys()))
print()

def show(o, path="", depth=0):
    if depth > 3:
        return
    if isinstance(o, dict):
        for k, v in o.items():
            if isinstance(v, (dict, list)):
                n = len(v)
                print(f"{'  '*depth}{path}.{k}  ({type(v).__name__}, len={n})")
                if n and n <= 12 and isinstance(v, list):
                    for i, x in enumerate(v[:12]):
                        print(f"{'  '*(depth+1)}[{i}]: {str(x)[:150]}")
                elif n and n <= 25 and isinstance(v, dict):
                    print(f"{'  '*(depth+1)}keys: {list(v.keys())[:25]}")
                show(v, f"{path}.{k}", depth + 1)
            else:
                s = str(v)
                if len(s) < 200:
                    print(f"{'  '*depth}{path}.{k} = {s}")
    elif isinstance(o, list):
        print(f"{'  '*depth}{path} = list(len={len(o)})")

show(d)
