#!/usr/bin/env python3
"""比对 cpp/out/<NAME>.csv 与 cpp/baseline/<NAME>.csv。
按 date 对齐：
  - 数值列：浮点容差比对（超差点 = abs>TOL_ABS 且 rel>TOL_REL）
  - 字符串列（如 ZIGZAG 的 tentative=True/False、direction=up/down）：要求精确相等

⚠ 本脚本**只会**比对两边都存在的列。若 C++ 少输出某列，该列会被静默跳过，
导致"点数变少却仍 PASS"的假绿。这里额外打印缺列告警；
要彻底堵住该漏洞请用 audit.py（它校验列覆盖与点数完整性）。"""
import sys
import os
import csv
import math
import glob

TOL_ABS = 1e-3
TOL_REL = 1e-4
HERE = os.path.dirname(os.path.abspath(__file__))
BASELINE = os.path.join(HERE, "baseline")
OUT = os.path.join(HERE, "out")


def load(path):
    with open(path, newline="") as f:
        rows = list(csv.reader(f))
    if not rows:
        return [], []
    return rows[0], rows[1:]


def try_num(v):
    """数值字符串 -> float；非数值（True/False/up/down 等）-> None。"""
    try:
        return float(v)
    except ValueError:
        return None


def main():
    if len(sys.argv) > 1:
        names = sys.argv[1:]
    else:
        names = sorted(os.path.basename(p)[:-4] for p in glob.glob(os.path.join(BASELINE, "*.csv")))

    all_ok = True
    for name in names:
        bp = os.path.join(BASELINE, f"{name}.csv")
        op = os.path.join(OUT, f"{name}.csv")
        if not os.path.exists(bp):
            print(f"[{name}] 无基准，跳过"); continue
        if not os.path.exists(op):
            print(f"[{name}] 无 C++ 输出（未实现/未编译）"); all_ok = False; continue

        bh, bd = load(bp)
        oh, od = load(op)
        bidx = {h: i for i, h in enumerate(bh)}
        oidx = {h: i for i, h in enumerate(oh)}
        cols = [c for c in bh if c != "date" and c in oidx]
        missing = [c for c in bh if c != "date" and c not in oidx]
        bdates = {r[0]: r for r in bd}

        max_abs = 0.0
        max_rel = 0.0
        mism = 0
        checked = 0
        extra = 0
        for r in od:
            d = r[0]
            if d not in bdates:
                continue
            brow = bdates[d]
            for c in cols:
                bv = brow[bidx[c]]
                ov = r[oidx[c]]
                if bv == "" and ov == "":
                    continue
                if bv == "":
                    # 基准为 NaN（pandas 的预热空值）：C++ 的"扩展窗口值"不算错，单独统计
                    extra += 1
                    continue
                if ov == "":
                    mism += 1          # 基准有值而 C++ 为空：是真错
                    continue
                bf = try_num(bv)
                of = try_num(ov)
                if bf is None or of is None:
                    # 字符串列：要求精确相等
                    checked += 1
                    if bv != ov:
                        mism += 1
                    continue
                if math.isnan(bf) and math.isnan(of):
                    continue
                if math.isnan(bf) != math.isnan(of):
                    mism += 1
                    continue
                diff = abs(bf - of)
                denom = abs(bf) if abs(bf) > 1e-12 else 1.0
                rel = diff / denom
                checked += 1
                if diff > max_abs:
                    max_abs = diff
                if rel > max_rel:
                    max_rel = rel
                if diff > TOL_ABS and rel > TOL_REL:
                    mism += 1
        ok = mism == 0 and not missing
        all_ok = all_ok and ok
        print(f"[{name:12s}] {'PASS' if ok else 'FAIL'} | 比对 {checked} 点 | "
              f"max_abs={max_abs:.3e} max_rel={max_rel:.3e} | 超差 {mism}"
              + (f" | 预热额外值 {extra}" if extra else "")
              + (f" | ⚠ 缺列: {','.join(missing)}" if missing else ""))

    print("ALL", "PASS" if all_ok else "FAIL")
    sys.exit(0 if all_ok else 1)


if __name__ == "__main__":
    main()
