"""RPS 排名原语（横截面百分位 ×100，method="average"，NaN 保留）——全项目唯一实现。

RPS 定义：某标的的 N 日涨幅，在「当日同一排名空间（全市场 / 同行业 / 同概念 /
同概念指数集合）全部标的」中的百分位排名 ×100。当日无数据（NaN）的标的自动
剔除：不占名次、不参与百分位分母。

此前同一口径散落在 4 处（rps_series_cache 全量/追加、rps_grouped_cache 组内、
rps_add_rps1 迁移、api/main legacy 实时路径），各自内联 pandas 表达式，存在
口径漂移风险。现统一收敛到本模块，任何 RPS 数值都经此产生。

离线：纯 numpy/pandas 计算，无 IO。
"""

import numpy as np
import pandas as pd


def rank_series_pct(s):
    """单列（pandas Series）百分位排名 ×100 → Series。NaN 不占名次（na_option='keep'）。"""
    return s.rank(pct=True, method="average") * 100.0


def rank_rows_pct(M):
    """2D (rows, cols) 逐行百分位排名 ×100 → float64 (rows, cols)。

    每一行独立做一次横截面排名（行=排名单元：横截面宇宙为「交易日」，
    组内展平后为「交易日×N 档」）。NaN keep：该格不占名次、不进分母。
    """
    return (
        pd.DataFrame(np.asarray(M, dtype=np.float64))
        .rank(axis=1, pct=True, method="average")
        .to_numpy(dtype=np.float64)
        * 100.0
    )
