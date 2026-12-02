# -*- coding: utf-8 -*-
"""通用截面 IC / RankIC 计算与可视化接口（不绑定任何具体因子）。

口径说明
--------
IC 与 RankIC 都是"逐日横截面"上因子值与未来收益的相关系数，区别仅在于用原始值还是排名：

  数据对齐 : 因子面板 F(日期×资产) 与前向收益面板 R(日期×资产)，
             R[t,i] = close[t+h]/close[t] - 1（h 为预测期限，复权）。
  逐日截面 : 取 F、R 同时有效的资产构成配对 (f_i, r_i)。
  IC       : Pearson 相关  IC_t = cov(f,r)/(σ_f·σ_r)，用原始值，衡量线性关系，对极值敏感。
  RankIC   : Spearman 相关 RankIC_t = corr(rank(f), rank(r))，先截面内换排名再 Pearson，
             只衡量单调关系，对极值稳健，是因子评价常用口径。
  聚合     : 均值 / 标准差 / ICIR=mean/std（年化 ×√252）/ 正负占比 / t 统计量；
             序列本身用于每日 IC+滚动均值、累计 IC、月/年度柱状、IC 衰减等可视化。

通用入口
--------
    ic_series(F, R) / rank_ic_series(F, R)      逐日序列
    cross_sectional_ic(F, R, method=...)        统一底层
    ic_summary(ic) / summary_table(ic, rank_ic) 聚合统计
    ic_decay(F, close, horizons)                不同预测期限的 IC/RankIC
    analyze(F, close=..., horizon=...)          一站式 -> ICAnalysis（含 .plot(outdir)）

只依赖 numpy / pandas；可视化委托 visualize（报告版式）。
"""
from __future__ import annotations

from dataclasses import dataclass, field
from typing import Dict, Iterable, List, Optional

import numpy as np
import pandas as pd

TRADING_DAYS = 252
METHODS = ("pearson", "spearman")


# ---------------------------------------------------------------------- #
# 基础：前向收益与逐日截面相关
# ---------------------------------------------------------------------- #
def forward_returns(close: pd.DataFrame, horizon: int = 21, log: bool = False) -> pd.DataFrame:
    """d 日信号对应 d -> d+horizon 的收益（默认简单收益，log=True 为对数收益）。"""
    if log:
        return np.log(close.shift(-horizon)) - np.log(close)
    return close.shift(-horizon) / close - 1.0


def _aligned_pair(factor: pd.DataFrame, returns: pd.DataFrame):
    r = returns.reindex(index=factor.index, columns=factor.columns)
    mask = factor.notna() & r.notna()
    return factor.where(mask), r.where(mask), mask.sum(axis=1)


def _row_pearson(x: pd.DataFrame, y: pd.DataFrame) -> pd.Series:
    xc = x.sub(x.mean(axis=1), axis=0)
    yc = y.sub(y.mean(axis=1), axis=0)
    num = (xc * yc).sum(axis=1)
    den = np.sqrt((xc ** 2).sum(axis=1) * (yc ** 2).sum(axis=1))
    return num / den.replace(0.0, np.nan)


def cross_sectional_ic(
    factor: pd.DataFrame, returns: pd.DataFrame,
    method: str = "pearson", min_obs: int = 5,
) -> pd.Series:
    """逐日横截面相关。method='pearson' -> IC；'spearman' -> RankIC。"""
    if method not in METHODS:
        raise ValueError(f"method must be one of {METHODS}, got {method!r}")
    x, y, n = _aligned_pair(factor, returns)
    if method == "spearman":
        x = x.rank(axis=1)
        y = y.rank(axis=1)
    ic = _row_pearson(x, y)
    ic = ic.where(n >= min_obs)
    ic.name = "RankIC" if method == "spearman" else "IC"
    return ic.dropna()


def ic_series(factor: pd.DataFrame, returns: pd.DataFrame, min_obs: int = 5) -> pd.Series:
    """IC（Pearson）逐日序列。"""
    return cross_sectional_ic(factor, returns, "pearson", min_obs)


def rank_ic_series(factor: pd.DataFrame, returns: pd.DataFrame, min_obs: int = 5) -> pd.Series:
    """RankIC（Spearman）逐日序列。"""
    return cross_sectional_ic(factor, returns, "spearman", min_obs)


# ---------------------------------------------------------------------- #
# 聚合统计
# ---------------------------------------------------------------------- #
def ic_summary(ic: pd.Series, periods_per_year: int = TRADING_DAYS) -> Dict[str, float]:
    ic = ic.dropna()
    n = int(ic.size)
    mean = float(ic.mean()) if n else np.nan
    std = float(ic.std()) if n > 1 else np.nan
    icir = mean / std if std and std > 0 else np.nan
    t_stat = mean / (std / np.sqrt(n)) if std and std > 0 and n else np.nan
    return {
        "mean": mean,
        "std": std,
        "icir": icir,
        "icir_annual": icir * np.sqrt(periods_per_year) if np.isfinite(icir) else np.nan,
        "positive_frac": float((ic > 0).mean()) if n else np.nan,
        "negative_frac": float((ic < 0).mean()) if n else np.nan,
        "n_obs": n,
        "t_stat": t_stat,
    }


def summary_table(ic: pd.Series, rank_ic: pd.Series) -> pd.DataFrame:
    """IC 与 RankIC 的聚合统计对照表（行=指标，列=IC/RankIC）。"""
    return pd.DataFrame({"IC": ic_summary(ic), "RankIC": ic_summary(rank_ic)})


def period_ic_table(ic: pd.Series, freq: str = "Y") -> pd.DataFrame:
    """年度(freq='Y')或月度(freq='M')的平均 IC 与 ICIR。"""
    key = ic.index.year if freq == "Y" else ic.index.to_period("M")
    rows = []
    for period, sub in ic.groupby(key):
        st = ic_summary(sub)
        rows.append({"period": str(period), "mean_ic": st["mean"],
                     "icir": st["icir"], "n_obs": st["n_obs"]})
    if not rows:
        return pd.DataFrame(columns=["period", "mean_ic", "icir", "n_obs"]).set_index("period")
    return pd.DataFrame(rows).set_index("period")


def monthly_ic_pivot(ic: pd.Series) -> Dict[str, pd.DataFrame]:
    """{'mean': 月×年 平均IC, 'icir': 月×年 ICIR}，index=月份1-12，columns=年份。"""
    df = pd.DataFrame({"ic": ic, "year": ic.index.year, "month": ic.index.month})
    mean = df.groupby(["month", "year"])["ic"].mean().unstack("year")
    std = df.groupby(["month", "year"])["ic"].std().unstack("year")
    cnt = df.groupby(["month", "year"])["ic"].count().unstack("year")
    icir = (mean / std.replace(0.0, np.nan)).where(cnt >= 2)
    return {"mean": mean.reindex(range(1, 13)), "icir": icir.reindex(range(1, 13))}


def sampling_cumulative_ic(
    ic: pd.Series, horizon: int = 21, n_starts: int = 21,
) -> Dict[str, pd.Series]:
    """以 n_starts 个不同起始日每隔 horizon 日采样 IC 并累加，返回 {偏移: 累计Series}。"""
    curves = {}
    for s in range(n_starts):
        sub = ic.iloc[s::horizon]
        if len(sub):
            curves[f"start{s:02d}"] = sub.cumsum()
    return curves


def pick_extreme_curves(curves: Dict[str, pd.Series]) -> Dict[str, pd.Series]:
    """取期末累计值最高与最低的两条曲线。"""
    if not curves:
        return {}
    terminal = {k: float(v.iloc[-1]) for k, v in curves.items()}
    return {"highest": curves[max(terminal, key=terminal.get)],
            "lowest": curves[min(terminal, key=terminal.get)]}


def ic_decay(
    factor: pd.DataFrame, close: pd.DataFrame,
    horizons: Iterable[int] = (1, 5, 10, 21, 60), min_obs: int = 5,
) -> pd.DataFrame:
    """不同预测期限下的平均 IC / RankIC（IC 衰减曲线）。"""
    rows = []
    for h in horizons:
        fwd = forward_returns(close, h)
        rows.append({
            "horizon": h,
            "IC": float(ic_series(factor, fwd, min_obs).mean()),
            "RankIC": float(rank_ic_series(factor, fwd, min_obs).mean()),
        })
    return pd.DataFrame(rows).set_index("horizon")


# ---------------------------------------------------------------------- #
# 一站式接口
# ---------------------------------------------------------------------- #
@dataclass
class ICAnalysis:
    ic: pd.Series
    rank_ic: pd.Series
    summary: pd.DataFrame
    decay: pd.DataFrame = field(default_factory=pd.DataFrame)

    def plot(self, outdir: str, rolling: int = 21, prefix: str = "ic") -> List[str]:
        """输出通用 IC/RankIC 可视化（报告版式），返回文件路径列表。"""
        import os
        import visualize as viz
        os.makedirs(outdir, exist_ok=True)
        p = lambda name: os.path.join(outdir, f"{prefix}_{name}.png")
        paths = [
            viz.plot_ic_series(self.ic, p("pearson_series"), rolling=rolling,
                               title="IC（Pearson）", daily_label="每日IC"),
            viz.plot_ic_series(self.rank_ic, p("rank_series"), rolling=rolling,
                               title="RankIC（Spearman）", daily_label="每日RankIC"),
            viz.plot_ic_overlay(self.ic, self.rank_ic, p("ic_vs_rankic"), rolling=rolling),
            viz.plot_cumulative_ic(self.rank_ic, p("cumulative")),
            viz.plot_ic_histogram(self.ic, self.rank_ic, p("histogram")),
        ]
        if not self.decay.empty:
            paths.append(viz.plot_ic_decay(self.decay, p("decay")))
        if len(self.rank_ic):
            annual = period_ic_table(self.rank_ic, "Y")
            monthly = monthly_ic_pivot(self.rank_ic)
            paths.append(viz.plot_annual_ic(annual, p("annual")))
            paths.append(viz.plot_monthly_ic(monthly["mean"], p("monthly")))
        return paths


def analyze(
    factor: pd.DataFrame,
    returns: Optional[pd.DataFrame] = None,
    close: Optional[pd.DataFrame] = None,
    horizon: int = 21,
    horizons: Iterable[int] = (1, 5, 10, 21, 60),
    min_obs: int = 5,
) -> ICAnalysis:
    """一站式：给因子面板与（收益面板或收盘价），返回 ICAnalysis（含 .plot）。"""
    if returns is None:
        if close is None:
            raise ValueError("returns 与 close 至少提供一个")
        returns = forward_returns(close, horizon)
    ic = ic_series(factor, returns, min_obs)
    ric = rank_ic_series(factor, returns, min_obs)
    decay = ic_decay(factor, close, horizons, min_obs) if close is not None else pd.DataFrame()
    return ICAnalysis(ic=ic, rank_ic=ric, summary=summary_table(ic, ric), decay=decay)