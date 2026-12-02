# -*- coding: utf-8 -*-
"""聪明钱 V5 复现的评价管线（对应原文 PART 04）。

包含：
  - 截面 MAD 去极值、行业 + 对数市值中性化；
  - 前向 21 日复权收益、逐日截面 RankIC、ICIR（未年化）、负 IC 占比；
  - 年度 / 月度 RankIC 与 ICIR；
  - 21 个起始日每隔 21 日采样 RankIC 的累计曲线（取期末最高/最低两条）；
  - 五组市值加权、21 日调仓分层回测（收盘信号延后使用、不计费用）；
  - 相对第三组净值、单边股票换手率、单边行业权重换手率。

只依赖 numpy / pandas / scipy。
"""
from __future__ import annotations

from dataclasses import dataclass, field
from typing import List

import numpy as np
import pandas as pd

TRADING_DAYS = 252


# ---------------------------------------------------------------------- #
# 信号预处理
# ---------------------------------------------------------------------- #
def mad_winsorize_panel(panel: pd.DataFrame, scale: float = 5.0) -> pd.DataFrame:
    """逐日截面 MAD 去极值：clip 到 中位数 ± scale*1.4826*MAD。"""
    median = panel.median(axis=1)
    mad = panel.sub(median, axis=0).abs().median(axis=1)
    bound = (1.4826 * mad * scale).replace(0.0, np.inf)
    return panel.clip(lower=median - bound, upper=median + bound, axis=0)


def neutralize_panel(
    panel: pd.DataFrame, industry: pd.Series, cap: pd.DataFrame,
) -> pd.DataFrame:
    """逐日截面回归：信号 ~ 行业哑变量 + 对数市值，取残差（中性化）。"""
    logcap = np.log(cap.replace(0.0, np.nan))
    out = pd.DataFrame(np.nan, index=panel.index, columns=panel.columns)
    dummies = pd.get_dummies(industry, dtype=float)
    for date, row in panel.iterrows():
        mask = row.notna()
        codes = row.index[mask]
        if len(codes) < 5:
            continue
        y = row.loc[codes].to_numpy(dtype=float)
        X = dummies.reindex(codes).to_numpy(dtype=float)
        lc = logcap.loc[date, codes].to_numpy(dtype=float)
        lc = np.where(np.isfinite(lc), lc, np.nanmean(lc) if np.isfinite(lc).any() else 0.0)
        X = np.column_stack([X, lc])
        beta, *_ = np.linalg.lstsq(X, y, rcond=None)
        out.loc[date, codes] = y - X @ beta
    return out


def process_signal(
    signal: pd.DataFrame, industry: pd.Series, cap: pd.DataFrame,
) -> pd.DataFrame:
    """参与评价的日频信号：截面去极值 -> 行业/对数市值中性化。"""
    return neutralize_panel(mad_winsorize_panel(signal), industry, cap)


# ---------------------------------------------------------------------- #
# IC 相关计算统一复用通用模块 ic（此处再导出以保持 ev.* 调用兼容）
# ---------------------------------------------------------------------- #
from ic import (  # noqa: E402,F401
    forward_returns,
    ic_series,
    rank_ic_series,
    ic_summary,
    period_ic_table,
    monthly_ic_pivot,
    sampling_cumulative_ic,
    pick_extreme_curves,
)


# ---------------------------------------------------------------------- #
# 分层回测
# ---------------------------------------------------------------------- #
@dataclass
class BacktestResult:
    group_ret: pd.DataFrame                       # 日期 × 组 的日收益
    nav: pd.DataFrame                             # 日期 × 组 净值
    relative_nav: pd.DataFrame                    # 相对第三组净值
    stock_turnover: pd.DataFrame                  # 调仓日 × 组 单边股票换手
    industry_turnover: pd.DataFrame               # 调仓日 × 组 单边行业换手
    summary: pd.DataFrame = field(default_factory=pd.DataFrame)
    long_short_nav: pd.Series = field(default_factory=pd.Series)  # 多top空bottom 净值


def _split_groups(signal_row: pd.Series, n_groups: int) -> List[pd.Index]:
    order = signal_row.dropna().sort_values()
    if len(order) < n_groups:
        return []
    return [pd.Index(c) for c in np.array_split(order.index.to_numpy(), n_groups)]


def quintile_backtest(
    signal: pd.DataFrame,
    close: pd.DataFrame,
    cap: pd.DataFrame,
    industry: pd.Series,
    n_groups: int = 5,
    rebalance: int = 21,
    base_group: int = 2,
) -> BacktestResult:
    """五组市值加权、每 rebalance 日调仓；收盘信号延后一日生效；不计费用。"""
    daily_ret = close.pct_change().fillna(0.0)
    dates = signal.index
    valid_counts = signal.notna().sum(axis=1)
    first_valid = int(np.argmax(valid_counts.to_numpy() >= n_groups)) if (valid_counts >= n_groups).any() else 0

    weights: List[pd.Series] = [pd.Series(dtype=float) for _ in range(n_groups)]
    group_ret = pd.DataFrame(np.nan, index=dates, columns=range(n_groups))
    stock_to_rows, ind_to_rows = [], []

    for i, date in enumerate(dates):
        ret_today = daily_ret.loc[date]
        is_rebal = (i - first_valid) % rebalance == 0 and i >= first_valid
        # 当日收益由"上一调仓日收盘设定"的权重承担（信号延后使用）
        for g in range(n_groups):
            w = weights[g]
            if len(w) == 0:
                group_ret.iloc[i, g] = 0.0
                continue
            r = ret_today.reindex(w.index).fillna(0.0)
            port = float((w * r).sum())
            group_ret.iloc[i, g] = port
            weights[g] = w * (1.0 + r) / (1.0 + port)   # 买入持有漂移
        if is_rebal:
            chunks = _split_groups(signal.loc[date], n_groups)
            if chunks:
                cap_row = cap.loc[date]
                ind_map = industry
                for g, codes in enumerate(chunks):
                    c = cap_row.reindex(codes).fillna(0.0)
                    w_new = c / c.sum() if c.sum() > 0 else pd.Series(1.0 / len(codes), index=codes)
                    w_old = weights[g]
                    union = w_new.index.union(w_old.index)
                    dn = w_new.reindex(union).fillna(0.0)
                    do = w_old.reindex(union).fillna(0.0)
                    stock_to_rows.append((date, g, 0.5 * float((dn - do).abs().sum())))
                    ind_new = dn.groupby(ind_map.reindex(union)).sum()
                    ind_old = do.groupby(ind_map.reindex(union)).sum()
                    iu = ind_new.index.union(ind_old.index)
                    industry_to = 0.5 * float(
                        (ind_new.reindex(iu).fillna(0.0) - ind_old.reindex(iu).fillna(0.0)).abs().sum()
                    )
                    ind_to_rows.append((date, g, industry_to))
                    weights[g] = w_new

    group_ret = group_ret.fillna(0.0).iloc[first_valid:]
    nav = (1.0 + group_ret).cumprod()
    base = group_ret[base_group] if base_group in group_ret.columns else group_ret.iloc[:, 0]
    relative_nav = (1.0 + group_ret.sub(base, axis=0)).cumprod()

    stock_turnover = pd.DataFrame(
        [(d, g, v) for d, g, v in stock_to_rows], columns=["date", "group", "turnover"],
    ).pivot(index="date", columns="group", values="turnover") if stock_to_rows else pd.DataFrame()
    industry_turnover = pd.DataFrame(
        [(d, g, v) for d, g, v in ind_to_rows], columns=["date", "group", "turnover"],
    ).pivot(index="date", columns="group", values="turnover") if ind_to_rows else pd.DataFrame()

    n = len(nav)

    def _perf(ret: pd.Series, nv: pd.Series) -> dict:
        ar = float(nv.iloc[-1] ** (TRADING_DAYS / max(len(nv), 1)) - 1.0)
        vol = float(ret.std() * np.sqrt(TRADING_DAYS)) if len(ret) > 1 else np.nan
        sharpe = float(ret.mean() / ret.std() * np.sqrt(TRADING_DAYS)) if len(ret) > 1 and ret.std() > 0 else np.nan
        mdd = float((nv / nv.cummax() - 1.0).min())
        calmar = ar / abs(mdd) if mdd < 0 else np.nan
        return {"annual_return": ar, "annual_vol": vol, "sharpe": sharpe,
                "max_drawdown": mdd, "calmar": calmar, "terminal_nav": float(nv.iloc[-1])}

    rows = {f"group{g + 1}": _perf(group_ret[g], nav[g]) for g in group_ret.columns}
    # 市场中性多空：多最高信号组、空最低信号组（ dollar-neutral，毛暴露 2 倍）
    ls_ret = group_ret.iloc[:, -1] - group_ret.iloc[:, 0]
    ls_nav = (1.0 + ls_ret).cumprod()
    rows["long_short"] = _perf(ls_ret, ls_nav)
    summary = pd.DataFrame(rows).T
    return BacktestResult(group_ret, nav, relative_nav, stock_turnover, industry_turnover,
                          summary, ls_nav)