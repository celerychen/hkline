# -*- coding: utf-8 -*-
"""聪明钱 V5 复现端到端入口：数据 -> 因子 -> 评价 -> 图表。

用法（仓库根目录或任意目录均可）：
    python src/py/run_demo.py                       # 合成数据演示（默认）
    python src/py/run_demo.py --days 756 --stocks 100
    python src/py/run_demo.py --source npz --npz-path real_market.npz

输出目录默认 src/py/output/，内含：
    figs/fig01_quintile_nav.png ... fig10_industry_turnover.png
    summary_ic.json / summary_quintile.csv / annual_ic.csv / monthly_ic.csv / rank_ic.csv

说明：合成数据用于在没有全市场真实分钟数据时演示算法机制；其 IC/分层数值
不等于原文真实回测数值（原文 2018-2024 全市场分钟量额），也不保证 V5 因子 IC 为正。
合成数据中的潜变量 alpha 随 panels.npz 的 planted 键保存，是已知有效的日频对照因子，
可用 run_ic_report.py --factor-key planted 演示正 IC 与全套通用 IC 图表。
接入真实数据请用 --source npz。
"""
from __future__ import annotations

import argparse
import json
import os
import time

import numpy as np
import pandas as pd

import data as data_mod
import evaluate as ev
import factor as fac
import ic as ic_mod
import visualize as viz

HERE = os.path.dirname(os.path.abspath(__file__))


def parse_args():
    p = argparse.ArgumentParser(description="聪明钱因子V5复现演示")
    p.add_argument("--source", choices=["synthetic", "npz", "tdx"], default="synthetic")
    p.add_argument("--npz-path", default=None, help="真实分钟量额 npz（--source npz 时必填）")
    p.add_argument("--tdx-root", default="C:/new_tdx64/vipdoc", help="通达信 vipdoc 根（--source tdx）")
    p.add_argument("--tdx-parquet", default="D:/BaiduNetdiskDownload/1分钟",
                   help="网盘 1 分钟 parquet 目录，用于扩展 lc1 未覆盖的交易日；传空串则仅用 lc1")
    p.add_argument("--tdx-years", default="2026", help="并入的 parquet 年份，逗号分隔（如 2026 或 2024,2025）")
    p.add_argument("--n-sh", type=int, default=120, help="沪市 lc1 股票数（--source tdx）")
    p.add_argument("--n-sz", type=int, default=80, help="深市 lc1 股票数（--source tdx）")
    p.add_argument("--days", type=int, default=504)
    p.add_argument("--stocks", type=int, default=80)
    p.add_argument("--minutes", type=int, default=240)
    p.add_argument("--seed", type=int, default=42)
    p.add_argument("--window", type=int, default=21, help="低频化滚动窗口（均值/标准差）")
    p.add_argument("--horizon", type=int, default=21, help="前向收益期限 / IC 预测期限")
    p.add_argument("--rebalance", type=int, default=21, help="调仓间隔（交易日）")
    p.add_argument("--groups", type=int, default=5)
    p.add_argument("--outdir", default=os.path.join(HERE, "output"))
    return p.parse_args()


def main() -> int:
    args = parse_args()
    outdir = args.outdir
    figdir = os.path.join(outdir, "figs")
    os.makedirs(figdir, exist_ok=True)

    t0 = time.time()
    if args.source == "npz":
        if not args.npz_path:
            raise SystemExit("--source npz 需要 --npz-path")
        market = data_mod.load_npz_market(args.npz_path)
    elif args.source == "tdx":
        years = tuple(y for y in args.tdx_years.split(",") if y)
        market = data_mod.load_tdx_minline(
            args.tdx_root, args.n_sh, args.n_sz,
            parquet_dir=(args.tdx_parquet or None), parquet_years=years,
        )
    else:
        market = data_mod.synthetic_market(
            days=args.days, stocks=args.stocks, minutes=args.minutes, seed=args.seed,
        )
    print(f"[data] source={args.source} days={len(market.dates)} stocks={len(market.codes)} "
          f"minutes={market._volume.shape[1]}  ({time.time()-t0:.1f}s)")
    if args.source == "synthetic":
        print("[note] 合成数据仅作算法机制演示，V5 因子 IC 不保证为正、不等于原文真实回测；"
              "正 IC 演示请用 run_ic_report.py --factor-key planted（植入对照因子）。")
    elif args.source == "tdx":
        print("[note] 真实 lc1 分钟数据（样本较短）；lc1 无市值/行业，等权 + 截面去均值中性化。")

    t1 = time.time()
    calculator = fac.VolumeMoneyRatioFactor()
    raw = fac.build_factor_panel(market.iter_days(), calculator)
    print(f"[factor] raw panel {raw.shape} finite={np.isfinite(raw.to_numpy()).mean():.2%} "
          f"({time.time()-t1:.1f}s)")

    signal = fac.rolling_signal(raw, args.window)
    processed = ev.process_signal(signal, market.industry, market.cap)
    analysis = ic_mod.analyze(processed, close=market.close, horizon=args.horizon)
    ic = analysis.rank_ic
    stats = ic_mod.ic_summary(ic)
    print("[ic] IC / RankIC 汇总:")
    print(analysis.summary.round(4).to_string())

    annual = ic_mod.period_ic_table(ic, "Y")
    monthly = ic_mod.monthly_ic_pivot(ic)
    curves = ic_mod.sampling_cumulative_ic(ic, args.horizon, n_starts=args.horizon)
    extreme = ic_mod.pick_extreme_curves(curves)
    term = {k: float(v.iloc[-1]) for k, v in curves.items()}
    print(f"[sampling] starts={len(curves)} terminal_range="
          f"[{min(term.values()):.2f}, {max(term.values()):.2f}]" if term else "[sampling] none")

    bt = ev.quintile_backtest(
        processed, market.close, market.cap, market.industry,
        n_groups=args.groups, rebalance=args.rebalance,
    )
    print("[quintile] annual_return / terminal_nav:")
    print(bt.summary.round(4).to_string())
    if not bt.stock_turnover.empty:
        print(f"[turnover] mean one-side stock={bt.stock_turnover.to_numpy().mean():.2%} "
              f"industry={bt.industry_turnover.to_numpy().mean():.2%}")

    # ---------------- 图表 ---------------- #
    paths = []
    paths.append(viz.plot_quintile_nav(bt.nav, os.path.join(figdir, "fig01_quintile_nav.png")))
    paths.append(viz.plot_relative_nav(bt.relative_nav, os.path.join(figdir, "fig02_relative_nav.png")))
    paths.append(viz.plot_daily_ic(ic, os.path.join(figdir, "fig03_daily_rank_ic.png"), args.window))
    paths.append(viz.plot_sampling_ic(extreme, os.path.join(figdir, "fig04_sampling_cum_ic.png")))
    paths.append(viz.plot_annual_ic(annual, os.path.join(figdir, "fig05_annual_ic.png")))
    paths.append(viz.plot_annual_icir(annual, os.path.join(figdir, "fig06_annual_icir.png")))
    paths.append(viz.plot_monthly_ic(monthly["mean"], os.path.join(figdir, "fig07_monthly_ic.png")))
    paths.append(viz.plot_monthly_icir(monthly["icir"], os.path.join(figdir, "fig08_monthly_icir.png")))
    if not bt.stock_turnover.empty:
        paths.append(viz.plot_stock_turnover(bt.stock_turnover, os.path.join(figdir, "fig09_stock_turnover.png")))
    if not bt.industry_turnover.empty:
        paths.append(viz.plot_industry_turnover(bt.industry_turnover, os.path.join(figdir, "fig10_industry_turnover.png")))

    # 通用 IC / RankIC 接口的一站式可视化（IC Pearson + RankIC Spearman + 对比/累计/分布/衰减）
    ic_paths = analysis.plot(os.path.join(outdir, "figs_ic"), rolling=args.window, prefix="ic")

    # ---------------- 汇总落盘 ---------------- #
    with open(os.path.join(outdir, "summary_ic.json"), "w", encoding="utf-8") as f:
        json.dump({"IC": ic_mod.ic_summary(analysis.ic), "RankIC": stats},
                  f, ensure_ascii=False, indent=2)
    analysis.summary.to_csv(os.path.join(outdir, "summary_ic.csv"), encoding="utf-8-sig")
    analysis.decay.to_csv(os.path.join(outdir, "ic_decay.csv"), encoding="utf-8-sig")
    bt.summary.to_csv(os.path.join(outdir, "summary_quintile.csv"), encoding="utf-8-sig")
    annual.to_csv(os.path.join(outdir, "annual_ic.csv"), encoding="utf-8-sig")
    monthly["mean"].to_csv(os.path.join(outdir, "monthly_ic.csv"), encoding="utf-8-sig")
    ic.to_csv(os.path.join(outdir, "rank_ic.csv"), encoding="utf-8-sig")
    # 保存面板，供通用 ic 接口复用（无需重算因子）
    # planted：合成数据的潜变量 alpha（阳性对照日频因子；真实 npz 数据无此键）
    save_kwargs = dict(
        signal=processed.to_numpy(), close=market.close.to_numpy(),
        cap=market.cap.to_numpy(), industry=market.industry.to_numpy(),
        dates=market.dates.values.astype("datetime64[ns]"),
        codes=market.codes.values.astype(str), raw=raw.to_numpy(),
    )
    if market.alpha is not None:
        save_kwargs["planted"] = np.asarray(market.alpha, dtype=np.float64)
    np.savez(os.path.join(outdir, "panels.npz"), **save_kwargs)

    print(f"[out] {len(paths)} V5 figures -> {figdir}")
    print(f"[out] {len(ic_paths)} generic IC figures -> {os.path.join(outdir, 'figs_ic')}")
    print(f"[done] total {time.time()-t0:.1f}s")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())