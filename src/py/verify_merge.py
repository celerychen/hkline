# -*- coding: utf-8 -*-
"""一致性验收：网盘 1 分钟 parquet（2026）vs 通达信 lc1，重叠期逐分钟比对。

口径：parquet 的 09:30 首分钟量额折叠进 09:31 后与 lc1 对齐（lc1 本身即该口径）。
只读，不写任何数据。用法：
    python src/py/verify_merge.py [--n-sh 120] [--n-sz 80] [--max-codes 40]
"""
from __future__ import annotations

import argparse
import os

import numpy as np
import pandas as pd

import data as data_mod

HERE = os.path.dirname(os.path.abspath(__file__))


def parse_args():
    p = argparse.ArgumentParser(description="lc1 vs parquet 一致性验收")
    p.add_argument("--tdx-root", default="C:/new_tdx64/vipdoc")
    p.add_argument("--parquet-dir", default="D:/BaiduNetdiskDownload/1分钟")
    p.add_argument("--n-sh", type=int, default=120)
    p.add_argument("--n-sz", type=int, default=80)
    p.add_argument("--max-codes", type=int, default=40, help="最多抽查股票数")
    return p.parse_args()


def main() -> int:
    args = parse_args()
    lc1 = data_mod._lc1_frames(args.tdx_root, args.n_sh, args.n_sz, "sh60", "sz00")
    codes = sorted(lc1)[: args.max_codes]
    pqf = data_mod._load_parquet_frames(args.parquet_dir, codes, ("2026",))

    rows = []
    n_fold = 0
    for code in codes:
        lc = lc1[code]
        pq = pqf.get(code)
        if pq is None:
            continue
        overlap = sorted(set(lc["ymd"]) & set(pq["ymd"]))
        if not overlap:
            continue
        lc = lc[lc["ymd"].isin(overlap)]
        pq = pq[pq["ymd"].isin(overlap)]
        m = lc.merge(pq, on=["ymd", "time"], suffixes=("_lc", "_pq"), how="inner")
        # close 用 float32 容差（lc1 以 float32 存储，39.99 -> 39.990002）；量额用精确相等
        tol = {"close": 5e-3, "vol": 1e-6, "amt": 1e-6}
        for field, a, b in (("close", "close_lc", "close_pq"),
                            ("vol", "vol_lc", "vol_pq"),
                            ("amt", "amt_lc", "amt_pq")):
            d = (m[a] - m[b]).abs()
            rel = (d / m[b].abs().replace(0, np.nan)).fillna(0.0)
            rows.append((code, len(overlap), field, len(m),
                         float((d < tol[field]).mean()), float(d.max()),
                         float((rel > 0.01).mean())))
    df = pd.DataFrame(rows, columns=["code", "n_days", "field", "n_bars",
                                     "match_frac", "max_abs", "frac_reldiff_gt1pct"])
    if df.empty:
        print("no overlap between lc1 and parquet 2026")
        return 1
    print(f"抽查股票 {df.code.nunique()} 只；重叠交易日 {df.n_days.max()} 天")
    print("按字段汇总（match_frac=容差内相等比例；close 容差 5e-3 因 lc1 为 float32）:")
    print(df.groupby("field")[["n_bars", "match_frac", "max_abs", "frac_reldiff_gt1pct"]]
          .agg({"n_bars": "sum", "match_frac": "mean", "max_abs": "max",
                "frac_reldiff_gt1pct": "mean"})
          .round(6).to_string())
    worst = df.sort_values("match_frac").head(5)
    print("最低一致性的 (code,field):")
    print(worst.to_string(index=False))
    print("说明：重叠日以 lc1 为准并入（lc1 为客户端最新修订）；parquet 仅补 lc1 未覆盖的交易日。")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
