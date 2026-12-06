#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""阶段 G 验收：分支矩阵逐值对拍（我们的 C++ vs Python 基线）

用法：python3 compare_ext.py <cpp_out_dir> <baseline_dir>
"""
import csv, os, sys, math

TOL_ABS = 1e-3
TOL_REL = 1e-4


def load(path):
    with open(path, newline="", encoding="utf-8") as f:
        rows = list(csv.reader(f))
    if not rows:
        return [], []
    return rows[0], rows[1:]


def col_vals(header, rows, name):
    """取一列的数值；非数值内容（如 ZIGZAG 的 True/False 字符串列）返回 None。"""
    if name not in header:
        return None
    i = header.index(name)
    out = []
    numeric = True
    for r in rows:
        if i >= len(r):
            out.append(None)
            continue
        v = r[i].strip()
        if not v:
            out.append(None)
            continue
        try:
            out.append(float(v))
        except ValueError:
            numeric = False
            break
    if not numeric:
        return None
    return out


def compare(baseline_csv, cpp_csv):
    bh, bd = load(baseline_csv)
    oh, od = load(cpp_csv)
    report = []
    for name in bh:
        if name == "date":
            continue
        b = col_vals(bh, bd, name)
        c = col_vals(oh, od, name)
        if c is None:
            report.append((name, "MISSING", 0, 0.0, 0.0, 0, 0, 0, 0.0))
            continue
        both = 0
        maxabs = 0.0
        maxrel = 0.0
        bad = 0
        b_only = 0
        c_only = 0
        # 该列的值域（用于值域相对误差；差值型序列在过零处逐点相对误差会失真）
        finite = [v for v in b if v is not None] + [v for v in c if v is not None]
        span = (max(finite) - min(finite)) if finite else 0.0
        for x, y in zip(b, c):
            if x is None and y is None:
                continue
            if x is None:
                c_only += 1
                continue
            if y is None:
                b_only += 1
                continue
            both += 1
            d = abs(x - y)
            if d > maxabs:
                maxabs = d
            if x != 0:
                rel = d / abs(x)
                if rel > maxrel:
                    maxrel = rel
            # 判据：绝对误差超限 **且** 值域相对误差超限才算超差点。
            # 不用逐点相对误差 —— 差值型序列（DIF/DEA/MACD/SLOPE）在过零附近
            # 相对误差会失真（分母趋零），实测过零处 rel 可达 0.9 而值域比仅 1e-5。
            # 也因此不能用绝对误差单判：MA_LINE 是价格量纲（值域数千），
            # 0.008 的 float32 误差只占值域的 1e-5，属正常精度噪声。
            if d > TOL_ABS and (span <= 0 or d / span > TOL_REL):
                bad += 1
        if span > 0:
            rng = maxabs / span
        else:
            rng = 0.0
        report.append((name, "OK" if bad == 0 else "DIFF", both, maxabs, maxrel, bad, b_only, c_only, rng))
    return report


def main():
    cpp_dir = sys.argv[1] if len(sys.argv) > 1 else "out_ext"
    base_dir = sys.argv[2] if len(sys.argv) > 2 else "baseline_ext"
    tags = sorted(f[:-4] for f in os.listdir(base_dir) if f.endswith(".csv"))
    total_bad = 0
    print("%-18s %-22s %-6s %-11s %-11s %-11s %s" % ("用例", "列", "有效点", "max_abs", "max_rel", "值域比", "结论"))
    print("-" * 92)
    for tag in tags:
        cpp_path = os.path.join(cpp_dir, tag + ".csv")
        if not os.path.exists(cpp_path):
            print("%-18s %-22s %s" % (tag, "-", "CPP 输出缺失"))
            total_bad += 1
            continue
        for name, status, both, maxabs, maxrel, bad, b_only, c_only, rng in compare(
                os.path.join(base_dir, tag + ".csv"), cpp_path):
            flag = status
            if status == "DIFF":
                total_bad += 1
                flag = "DIFF(%d)" % bad
            extra = ""
            if b_only or c_only:
                extra = " [pyOnly=%d cppOnly=%d]" % (b_only, c_only)
            print("%-18s %-22s %-6d %-11.4g %-11.4g %-11.4g %s%s" % (
                tag, name, both, maxabs, maxrel, rng, flag, extra))
    print("-" * 92)
    print("超差列数：%d" % total_bad)
    return 1 if total_bad else 0


if __name__ == "__main__":
    sys.exit(main())
