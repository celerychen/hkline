# -*- coding: utf-8 -*-
"""通用 IC / RankIC 报告独立入口（不依赖聪明钱 V5 因子计算）。

可直接作用于：
  - run_demo.py 产出的 panels.npz（含 signal/raw 因子面板与 close）；
  - 任意符合 schema 的因子 npz：至少含 factor(或 signal/raw) 与 close，以及 dates/codes。

用法：
    python src/py/run_ic_report.py --panels src/py/output/panels.npz
    python src/py/run_ic_report.py --panels my_factor.npz --factor-key factor --horizon 21

输出：IC/RankIC 汇总打印 + summary csv + 通用 IC 可视化（报告版式）。
计算口径见 ic.py 模块 docstring（IC=Pearson 截面相关，RankIC=Spearman 截面相关）。
"""
from __future__ import annotations

import argparse
import os

import numpy as np
import pandas as pd

import ic as ic_mod

HERE = os.path.dirname(os.path.abspath(__file__))


def parse_args():
    p = argparse.ArgumentParser(description="通用 IC/RankIC 报告")
    p.add_argument("--panels", default=os.path.join(HERE, "output", "panels.npz"))
    p.add_argument("--factor-key", default="signal", help="npz 中因子面板键（signal/raw/factor）")
    p.add_argument("--horizon", type=int, default=21)
    p.add_argument("--rolling", type=int, default=21)
    p.add_argument("--outdir", default=os.path.join(HERE, "output", "ic_report"))
    return p.parse_args()


def main() -> int:
    args = parse_args()
    with np.load(args.panels, allow_pickle=False) as z:
        key = args.factor_key if args.factor_key in z else "factor"
        factor = np.asarray(z[key], dtype=np.float64)
        close = np.asarray(z["close"], dtype=np.float64)
        dates = pd.DatetimeIndex(pd.to_datetime(z["dates"]))
        codes = pd.Index(np.asarray(z["codes"]).astype(str))
    factor_df = pd.DataFrame(factor, index=dates, columns=codes)
    close_df = pd.DataFrame(close, index=dates, columns=codes)

    analysis = ic_mod.analyze(factor_df, close=close_df, horizon=args.horizon)
    print(f"[ic] factor_key={key} horizon={args.horizon} obs={len(analysis.rank_ic)}")
    print(analysis.summary.round(4).to_string())
    if not analysis.decay.empty:
        print("[decay]")
        print(analysis.decay.round(4).to_string())

    os.makedirs(args.outdir, exist_ok=True)
    paths = analysis.plot(args.outdir, rolling=args.rolling, prefix="ic")
    analysis.summary.to_csv(os.path.join(args.outdir, "summary_ic.csv"), encoding="utf-8-sig")
    analysis.decay.to_csv(os.path.join(args.outdir, "ic_decay.csv"), encoding="utf-8-sig")
    analysis.rank_ic.to_csv(os.path.join(args.outdir, "rank_ic.csv"), encoding="utf-8-sig")
    analysis.ic.to_csv(os.path.join(args.outdir, "ic.csv"), encoding="utf-8-sig")
    print(f"[out] {len(paths)} figures -> {args.outdir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())