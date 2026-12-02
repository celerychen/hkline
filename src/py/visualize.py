# -*- coding: utf-8 -*-
"""聪明钱 V5 复现的可视化（复刻原文报告版式）。

版式特征：米色页面底 + 深色报告头（金色小标 + 白色大标题 + 金色下划线）+
浅色绘图区 + 顶部小图例 + 页脚 RESEARCH OUTPUT / FACTOR RESEARCH · SIGNAL ANALYZER。
配色沿用 matplotlib tab10（蓝/橙/绿/红/紫…），与原文图一致。

仅复刻版式与配色，不复制作者水印/公众号标识。
"""
from __future__ import annotations

import os
from typing import Dict

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
import pandas as pd
from matplotlib.patches import Rectangle

# 中文字体（Windows 自带雅黑/黑体）
plt.rcParams["font.sans-serif"] = ["Microsoft YaHei", "SimHei", "Noto Sans CJK SC", "DejaVu Sans"]
plt.rcParams["axes.unicode_minus"] = False

BEIGE = "#e9e5de"
HEADER = "#202a2c"
GOLD = "#c9973a"
PLOT_BG = "#f8f8f8"
FOOT = "#9a958c"
TAB = list(plt.get_cmap("tab10").colors)

GROUP_LABELS = ["第一组（最低）", "第二组", "第三组", "第四组", "第五组（最高）"]


def report_figure(title: str, meta: str, xlabel: str = "日期"):
    """创建报告版式画布，返回 (fig, ax)。"""
    fig = plt.figure(figsize=(10.8, 5.9), dpi=110, facecolor=BEIGE)
    fig.patches.append(Rectangle((0.02, 0.80), 0.96, 0.17, transform=fig.transFigure,
                                 facecolor=HEADER, edgecolor="none", zorder=0))
    fig.patches.append(Rectangle((0.09, 0.822), 0.06, 0.006, transform=fig.transFigure,
                                 facecolor=GOLD, edgecolor="none", zorder=1))
    fig.text(0.09, 0.935, "QUANTITATIVE RESEARCH / SIGNAL ANALYTICS",
             color=GOLD, fontsize=8, weight="bold")
    fig.text(0.95, 0.935, meta, color="#cfd4d6", fontsize=7, ha="right")
    fig.text(0.09, 0.862, title, color="white", fontsize=17, weight="bold")
    fig.text(0.09, 0.055, "RESEARCH OUTPUT", color=FOOT, fontsize=7)
    fig.text(0.95, 0.055, "FACTOR RESEARCH · SIGNAL ANALYZER", color=FOOT, fontsize=7, ha="right")

    ax = fig.add_axes([0.09, 0.16, 0.86, 0.56])
    ax.set_facecolor(PLOT_BG)
    ax.grid(axis="y", color="#dddddd", linewidth=0.7, zorder=0)
    ax.set_axisbelow(True)
    for spine in ("top", "right"):
        ax.spines[spine].set_visible(False)
    ax.spines["left"].set_color("#bbbbbb")
    ax.spines["bottom"].set_color("#bbbbbb")
    ax.tick_params(colors="#666666", labelsize=8)
    ax.set_xlabel(xlabel, color="#666666", fontsize=9)
    return fig, ax


def _legend(ax, ncol=4):
    ax.legend(loc="lower left", bbox_to_anchor=(0.0, 1.0), ncol=ncol,
              frameon=False, fontsize=8, handlelength=2.2, columnspacing=1.4)


def _date_ticks(ax, index):
    years = sorted(set(index.year))
    ticks = [index[index.year == y][0] for y in years if (index.year == y).any()]
    ax.set_xticks(ticks)
    ax.set_xticklabels([str(y) for y in years], rotation=30, ha="right")


def _save(fig, path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    fig.savefig(path, dpi=110, facecolor=fig.get_facecolor())
    plt.close(fig)
    return path


# ---------------------------------------------------------------------- #
# 各图
# ---------------------------------------------------------------------- #
def plot_quintile_nav(nav: pd.DataFrame, path: str, title: str = "聪明钱V5五组净值") -> str:
    fig, ax = report_figure(title, f"LINE · {len(nav):,} OBS · {nav.shape[1]} SERIES")
    for g in nav.columns:
        ax.plot(nav.index, nav[g], color=TAB[g % 10], linewidth=1.3,
                label=GROUP_LABELS[g] if g < len(GROUP_LABELS) else f"第{g+1}组", zorder=3)
    _date_ticks(ax, nav.index)
    _legend(ax, ncol=4)
    return _save(fig, path)


def plot_relative_nav(rel: pd.DataFrame, path: str, title: str = "各组相对第三组收益净值") -> str:
    return plot_quintile_nav(rel, path, title)


def plot_ic_series(ic: pd.Series, path: str, rolling: int = 21, title: str = "IC",
                   daily_label: str = "每日IC", roll_label: str | None = None) -> str:
    """通用每日 IC 序列 + 滚动均值线。"""
    roll_label = roll_label or f"{rolling}日平均"
    fig, ax = report_figure(title, f"LINE · {len(ic):,} OBS · 2 SERIES")
    ax.plot(ic.index, ic.to_numpy(), color=TAB[0], linewidth=1.0, label=daily_label, zorder=3)
    ax.plot(ic.index, ic.rolling(rolling).mean().to_numpy(), color=TAB[1],
            linewidth=1.4, label=roll_label, zorder=4)
    ax.axhline(0, color="#999999", linewidth=0.7, zorder=2)
    _date_ticks(ax, ic.index)
    _legend(ax, ncol=2)
    return _save(fig, path)


def plot_daily_ic(ic: pd.Series, path: str, window: int = 21,
                  title: str = "聪明钱V5的RankIC") -> str:
    return plot_ic_series(ic, path, rolling=window, title=title,
                          daily_label="每日RankIC", roll_label=f"{window}日平均RankIC")


def plot_ic_overlay(ic: pd.Series, rank_ic: pd.Series, path: str, rolling: int = 21,
                    title: str = "IC 与 RankIC 对比") -> str:
    fig, ax = report_figure(title, f"LINE · {len(ic):,} OBS · 2 SERIES")
    ax.plot(ic.index, ic.rolling(rolling).mean().to_numpy(), color=TAB[0],
            linewidth=1.4, label=f"IC {rolling}日均值", zorder=3)
    ax.plot(rank_ic.index, rank_ic.rolling(rolling).mean().to_numpy(), color=TAB[1],
            linewidth=1.4, label=f"RankIC {rolling}日均值", zorder=4)
    ax.axhline(0, color="#999999", linewidth=0.7, zorder=2)
    _date_ticks(ax, ic.index)
    _legend(ax, ncol=2)
    return _save(fig, path)


def plot_cumulative_ic(ic: pd.Series, path: str, title: str = "累计IC") -> str:
    fig, ax = report_figure(title, f"LINE · {len(ic):,} OBS · 1 SERIES")
    ax.plot(ic.index, ic.cumsum().to_numpy(), color=TAB[0], linewidth=1.4,
            label="累计IC", zorder=3)
    ax.axhline(0, color="#999999", linewidth=0.7, zorder=2)
    _date_ticks(ax, ic.index)
    _legend(ax, ncol=1)
    return _save(fig, path)


def plot_ic_histogram(ic: pd.Series, rank_ic: pd.Series, path: str, bins: int = 40,
                      title: str = "IC 分布") -> str:
    fig, ax = report_figure(title, f"HIST · {len(ic):,} OBS · 2 SERIES", xlabel="IC 值")
    ax.hist(ic.dropna().to_numpy(), bins=bins, color=TAB[0], alpha=0.55, label="IC", zorder=3)
    ax.hist(rank_ic.dropna().to_numpy(), bins=bins, color=TAB[1], alpha=0.55, label="RankIC", zorder=3)
    ax.set_ylabel("频数", color="#666666", fontsize=9)
    _legend(ax, ncol=2)
    return _save(fig, path)


def plot_ic_decay(decay: pd.DataFrame, path: str, title: str = "IC 衰减（不同预测期限）") -> str:
    fig, ax = report_figure(title, f"BAR · {len(decay)} OBS · 2 SERIES", xlabel="预测期限(日)")
    x = np.arange(len(decay))
    ax.bar(x - 0.18, decay["IC"].to_numpy(), width=0.36, color=TAB[0], label="IC", zorder=3)
    ax.bar(x + 0.18, decay["RankIC"].to_numpy(), width=0.36, color=TAB[1], label="RankIC", zorder=3)
    ax.set_xticks(x)
    ax.set_xticklabels([str(h) for h in decay.index])
    ax.axhline(0, color="#999999", linewidth=0.7, zorder=2)
    ax.set_ylabel("平均IC", color="#666666", fontsize=9)
    _legend(ax, ncol=2)
    return _save(fig, path)


def plot_sampling_ic(curves: Dict[str, pd.Series], path: str,
                     title: str = "不同起始日采样累计RankIC") -> str:
    fig, ax = report_figure(title, f"LINE · {len(curves)} SERIES")
    for i, (name, s) in enumerate(curves.items()):
        ax.plot(s.index, s.to_numpy(), color=TAB[i % 10], linewidth=1.3, label=name, zorder=3)
    allidx = sorted(set().union(*[set(s.index) for s in curves.values()])) if curves else []
    if allidx:
        _date_ticks(ax, pd.DatetimeIndex(allidx))
    _legend(ax, ncol=2)
    return _save(fig, path)


def _year_bar(table: pd.DataFrame, col: str, path: str, title: str, ylabel: str) -> str:
    fig, ax = report_figure(title, f"BAR · {len(table)} OBS · 1 SERIES", xlabel="年份")
    years = table.index.to_numpy()
    vals = table[col].to_numpy()
    ax.bar([str(y) for y in years], vals, color=[TAB[i % 10] for i in range(len(years))],
           width=0.6, zorder=3)
    ax.axhline(0, color="#999999", linewidth=0.7, zorder=2)
    ax.set_ylabel(ylabel, color="#666666", fontsize=9)
    return _save(fig, path)


def plot_annual_ic(table: pd.DataFrame, path: str, title: str = "年度平均RankIC") -> str:
    return _year_bar(table, "mean_ic", path, title, "平均RankIC")


def plot_annual_icir(table: pd.DataFrame, path: str, title: str = "年度ICIR") -> str:
    return _year_bar(table, "icir", path, title, "ICIR")


def _month_grouped_bar(pivot: pd.DataFrame, path: str, title: str, ylabel: str) -> str:
    years = list(pivot.columns)
    fig, ax = report_figure(title, f"BAR · 12 OBS · {len(years)} SERIES", xlabel="月份")
    months = pivot.index.to_numpy()
    n = len(years)
    width = 0.8 / max(n, 1)
    for j, y in enumerate(years):
        offset = (j - (n - 1) / 2) * width
        vals = pivot[y].to_numpy()
        ax.bar(months + offset, vals, width=width * 0.9, color=TAB[j % 10],
               label=f"{y}年", zorder=3)
    ax.axhline(0, color="#999999", linewidth=0.7, zorder=2)
    ax.set_xticks(months)
    ax.set_ylabel(ylabel, color="#666666", fontsize=9)
    _legend(ax, ncol=4)
    return _save(fig, path)


def plot_monthly_ic(pivot_mean: pd.DataFrame, path: str, title: str = "聪明钱V5月度平均RankIC") -> str:
    return _month_grouped_bar(pivot_mean, path, title, "平均RankIC")


def plot_monthly_icir(pivot_icir: pd.DataFrame, path: str, title: str = "聪明钱V5月度ICIR") -> str:
    return _month_grouped_bar(pivot_icir, path, title, "ICIR")


def _turnover_bar(turnover: pd.DataFrame, path: str, title: str, ylabel: str) -> str:
    mean = turnover.mean(axis=0)
    fig, ax = report_figure(title, f"BAR · {len(mean)} OBS · 1 SERIES", xlabel="分组")
    labels = [GROUP_LABELS[g] if g < len(GROUP_LABELS) else f"第{g+1}组" for g in mean.index]
    ax.bar(labels, mean.to_numpy(), color=[TAB[g % 10] for g in mean.index], width=0.6, zorder=3)
    ax.set_ylabel(ylabel, color="#666666", fontsize=9)
    ax.tick_params(axis="x", labelsize=8)
    return _save(fig, path)


def plot_stock_turnover(turnover: pd.DataFrame, path: str,
                        title: str = "五组平均单边股票换手率") -> str:
    return _turnover_bar(turnover, path, title, "单边换手率")


def plot_industry_turnover(turnover: pd.DataFrame, path: str,
                           title: str = "五组平均单边行业权重换手率") -> str:
    return _turnover_bar(turnover, path, title, "行业权重换手率")