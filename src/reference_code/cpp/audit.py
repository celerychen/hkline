#!/usr/bin/env python3
"""严格审计：在 compare.py 之外，独立验证 C++ 输出与 Python 基准的结构完整性。

compare.py 只比对"两边都存在的列"——若 C++ 少输出某列，它会被静默跳过，
导致"点数变少但仍然 PASS"的假绿。本脚本堵住这个漏检：

对每个指标检查：
  1. 行数一致，且日期集合完全相同（C++ 不得缺行/串日期）。
  2. 基准里每个非 date 列，C++ 输出都**必须**存在（否则就是漏实现）。
  3. 实际参与比对的点数 == 基准里非 NaN 的单元格总数（NaN 对 NaN 不计）。
     差值不为 0 说明有数据被悄悄跳过。
  4. 逐点比对，统计超差点（与 compare.py 同口径）。

用法: python audit.py [NAME ...]
"""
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


def try_num(v):
    """数值字符串 -> float；非数值（True/False/up/down 等）-> None。"""
    try:
        return float(v)
    except ValueError:
        return None


def load(path):
    with open(path, newline="") as f:
        rows = list(csv.reader(f))
    if not rows:
        return [], []
    return rows[0], rows[1:]


def main():
    if len(sys.argv) > 1:
        names = sys.argv[1:]
    else:
        names = sorted(os.path.basename(p)[:-4] for p in glob.glob(os.path.join(BASELINE, "*.csv")))

    all_ok = True
    print(f"{'指标':<14}{'行':>5} {'列覆盖':<8} {'点数 期望/实际':<18} {'缺失列':<16} {'超差':>5}  结论")
    print("-" * 90)
    for name in names:
        bp = os.path.join(BASELINE, f"{name}.csv")
        op = os.path.join(OUT, f"{name}.csv")
        if not os.path.exists(op):
            print(f"{name:<14}-- C++ 无输出"); all_ok = False; continue

        bh, bd = load(bp)
        oh, od = load(op)
        bidx = {h: i for i, h in enumerate(bh)}
        oidx = {h: i for i, h in enumerate(oh)}
        base_cols = [c for c in bh if c != "date"]

        # 1) 行数与日期集合
        bdates = [r[0] for r in bd]
        odates = [r[0] for r in od]
        rows_ok = len(bd) == len(od) and set(bdates) == set(odates)

        # 2) 列覆盖：基准每个非 date 列都必须出现在 C++ 输出里
        missing = [c for c in base_cols if c not in oidx]
        cols_ok = not missing

        # 3) 期望点数 = 基准非 NaN 单元格数（限 C++ 也有的列）
        cols = [c for c in base_cols if c in oidx]
        expected = 0
        bmap = {r[0]: r for r in bd}
        for r in bd:
            for c in cols:
                v = r[bidx[c]]
                if v != "" and not (v.lower() == "nan"):
                    expected += 1

        # 4) 实际比对 + 超差（与 compare.py 同口径）
        actual = 0
        mism = 0
        extra = 0
        max_abs = 0.0
        max_rel = 0.0
        for r in od:
            d = r[0]
            if d not in bmap:
                continue
            brow = bmap[d]
            for c in cols:
                bv = brow[bidx[c]]
                ov = r[oidx[c]]
                if bv == "" and ov == "":
                    continue
                if bv == "":
                    extra += 1          # 基准为 NaN：C++ 的预热值不计入比对
                    continue
                if ov == "":
                    mism += 1
                    continue
                bf = try_num(bv)
                of = try_num(ov)
                if bf is None or of is None:
                    # 字符串列：要求精确相等
                    actual += 1
                    if bv != ov:
                        mism += 1
                    continue
                if math.isnan(bf) and math.isnan(of):
                    continue
                if math.isnan(bf) != math.isnan(of):
                    mism += 1
                    continue
                actual += 1
                diff = abs(bf - of)
                denom = abs(bf) if abs(bf) > 1e-12 else 1.0
                rel = diff / denom
                max_abs = max(max_abs, diff)
                max_rel = max(max_rel, rel)
                if diff > TOL_ABS and rel > TOL_REL:
                    mism += 1

        ok = rows_ok and cols_ok and (expected == actual) and mism == 0
        all_ok = all_ok and ok
        print(f"{name:<14}{len(od):>5} {'全' if cols_ok else '缺!':<8} "
              f"{expected:>6}/{actual:<10}  {(','.join(missing)[:15] if missing else '-'):<16} "
              f"{mism:>5}  {'OK' if ok else 'FAIL'}"
              + (f"  [预热额外值 {extra}]" if extra else "")
              + ("" if rows_ok else "  [行数/日期不一致]"))
    print("-" * 90)
    print("AUDIT", "ALL OK" if all_ok else "FAIL")
    sys.exit(0 if all_ok else 1)


if __name__ == "__main__":
    main()
