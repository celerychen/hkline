# -*- coding: utf-8 -*-
"""聪明钱因子 V5（量额联合频域分解）核心算法复现。

复现自公众号「迪的量化笔记」《邪修！聪明钱因子V5，这一次的分层结果提升相当明显！》。
思想：不再挑选异常分钟，而是把每只股票的分钟成交量与成交额放进同一个联合频域空间，
用 SORTE 准则估计共同成分数 K，投影出"信号"量额，剩余为"噪声"量额，再接回均价比框架：

    V5 = 信号均价 / 噪声均价
    信号均价 = 信号成交额 / 信号成交量
    噪声均价 = 噪声成交额 / 噪声成交量

流程（与原文 PART 02 / PART 03 逐行对应）：
  1. 逐股、逐字段均方根(RMS)标准化；
  2. 分钟截面 MAD 去极值，再减去同一分钟的全市场截面均值；
  3. 沿分钟轴 FFT，量额频谱并排拼接为 N×2T，估计协方差并特征分解；
  4. SORTE 依特征值间距尾部方差选 K，投影 Z·Uk·Uk^H 得信号频谱，逆 FFT 加回截面均值得信号，
     标准化数据减信号得噪声；
  5. 乘回 RMS 还原单位，求两类重构均价之比得日频原值 F；
  6. 低频化信号 G = Mean21(F) / Std21(F)。

本模块只依赖 numpy / pandas，可独立单元测试。
"""
from __future__ import annotations

import numpy as np
import pandas as pd

# 结果表列顺序（与原文回填顺序一致）：因子原值 + 四类量额总量 + 两类均价 + 共同成分数
FACTOR_COLUMNS = [
    "factor",
    "signal_volume",
    "noise_volume",
    "signal_money",
    "noise_money",
    "signal_vwap",
    "noise_vwap",
    "components",
]


class VolumeMoneyRatioFactor:
    """量额联合分解的聪明钱 V5 日频因子计算器。

    输入为同一交易日的两张 "分钟 × 股票" 表：volume(成交量) 与 money(成交额)。
    """

    FACTOR_COLUMNS = FACTOR_COLUMNS

    def __init__(
        self,
        min_valid_minutes: int = 120,
        min_stocks: int = 20,
        mad_scale: float = 5.0,
        max_components: int = 8,
        eps: float = 1e-12,
    ):
        self.min_valid_minutes = min_valid_minutes
        self.min_stocks = min_stocks
        self.mad_scale = mad_scale
        self.max_components = max_components
        self.eps = eps

    # ------------------------------------------------------------------ #
    # 核心：单日联合分解 + 均价比
    # ------------------------------------------------------------------ #
    def calculate_factor(self, volume: pd.DataFrame, money: pd.DataFrame) -> pd.DataFrame:
        """Accept complete same-day minutes x stocks tables; money is turnover."""
        codes = pd.Index(np.asarray(volume.columns, dtype=str), name="code")
        result = pd.DataFrame(np.nan, index=codes, columns=self.FACTOR_COLUMNS)
        if len(volume) < self.min_valid_minutes or len(codes) < self.min_stocks:
            return result

        money = money.reindex(index=volume.index, columns=volume.columns)
        # stocks x fields (volume, turnover) x minutes; FFT only along minutes.
        values = np.stack(
            [volume.to_numpy(dtype=np.float64), money.to_numpy(dtype=np.float64)],
            axis=2,
        ).transpose(1, 2, 0)

        stock_rms = np.sqrt(np.mean(np.square(values), axis=2))
        valid_stock = (np.isfinite(stock_rms) & (stock_rms > self.eps)).all(axis=1)
        if int(valid_stock.sum()) < self.min_stocks:
            return result
        valid_codes = codes[valid_stock]
        values = values[valid_stock]
        stock_rms = stock_rms[valid_stock]
        scaled = values / stock_rms[:, :, None]

        # Minute-wise MAD, applied separately to standardized volume/turnover.
        minute_median = np.median(scaled, axis=0)
        minute_mad = np.median(np.abs(scaled - minute_median[None, :, :]), axis=0)
        robust_scale = 1.4826 * minute_mad
        bound = np.where(robust_scale > self.eps, self.mad_scale * robust_scale, np.inf)
        scaled = np.clip(
            scaled,
            (minute_median - bound)[None, :, :],
            (minute_median + bound)[None, :, :],
        )

        minute_center = scaled.mean(axis=0)
        centered = scaled - minute_center[None, :, :]
        spectrum = np.fft.fft(centered, axis=2, norm="ortho")
        joint_spectrum = spectrum.reshape(len(values), -1)
        covariance = joint_spectrum.conj().T @ joint_spectrum / (len(values) - 1)
        covariance = (covariance + covariance.conj().T) * 0.5
        eigenvalues, eigenvectors = np.linalg.eigh(covariance)
        order = np.argsort(eigenvalues.real)[::-1]
        eigenvalues = np.maximum(eigenvalues.real[order], 0.0)
        eigenvectors = eigenvectors[:, order]
        positive_count = int(np.sum(eigenvalues > max(eigenvalues[0] * 1e-10, self.eps)))
        if positive_count == 0:
            return result

        component_count = self.sorte_component_count(
            eigenvalues[:positive_count],
            max_components=min(self.max_components, positive_count),
            eps=self.eps,
        )
        signal_basis = eigenvectors[:, :component_count]
        signal_spectrum = (joint_spectrum @ signal_basis) @ signal_basis.conj().T
        signal = np.fft.ifft(
            signal_spectrum.reshape(spectrum.shape), axis=2, norm="ortho",
        ).real + minute_center[None, :, :]
        noise = scaled - signal

        # Restore each stock/field's original units and sum with signs intact.
        signal_total = (signal * stock_rms[:, :, None]).sum(axis=2)
        noise_total = (noise * stock_rms[:, :, None]).sum(axis=2)
        reference_total = np.abs(scaled).sum(axis=2)
        tolerance = self.eps * np.maximum(reference_total, 1.0) * stock_rms

        signal_vwap = np.divide(
            signal_total[:, 1], signal_total[:, 0],
            out=np.full(len(values), np.nan),
            where=np.abs(signal_total[:, 0]) > tolerance[:, 0],
        )
        noise_vwap = np.divide(
            noise_total[:, 1], noise_total[:, 0],
            out=np.full(len(values), np.nan),
            where=np.abs(noise_total[:, 0]) > tolerance[:, 0],
        )
        factor = np.divide(
            signal_vwap, noise_vwap,
            out=np.full(len(values), np.nan),
            where=(np.abs(noise_total) > tolerance).all(axis=1),
        )
        result.loc[valid_codes, self.FACTOR_COLUMNS] = np.column_stack([
            factor, signal_total[:, 0], noise_total[:, 0],
            signal_total[:, 1], noise_total[:, 1], signal_vwap, noise_vwap,
            np.full(len(values), component_count),
        ])
        return result.replace([np.inf, -np.inf], np.nan)

    # ------------------------------------------------------------------ #
    # SORTE：依特征值间距尾部方差选择共同成分数
    # ------------------------------------------------------------------ #
    @staticmethod
    def sorte_component_count(eigenvalues, max_components: int = 8, eps: float = 1e-12) -> int:
        """Same SORTE signal-dimension criterion as new.py."""
        eigenvalues = np.asarray(eigenvalues, dtype=np.float64)
        eigenvalues = eigenvalues[np.isfinite(eigenvalues)]
        if eigenvalues.size < 4:
            return 1
        eigenvalues = np.sort(eigenvalues)[::-1]
        gaps = eigenvalues[:-1] - eigenvalues[1:]
        largest_k = min(int(max_components), gaps.size - 2)
        if largest_k < 1:
            return 1
        scores = np.full(largest_k, np.inf, dtype=np.float64)
        for k in range(1, largest_k + 1):
            before_variance = np.var(gaps[k - 1:])
            after_variance = np.var(gaps[k:])
            scores[k - 1] = (after_variance + eps) / (before_variance + eps)
        return int(np.argmin(scores) + 1)

    # 原文 process_single_day 的薄封装：读入分钟量额后直接交给 calculate_factor
    def process_single_day(self, volume: pd.DataFrame, turnover: pd.DataFrame) -> pd.DataFrame:
        return self.calculate_factor(volume, turnover)


# ---------------------------------------------------------------------- #
# 面板级编排：逐日原值 F -> 21 日均值/标准差信号 G
# ---------------------------------------------------------------------- #
def build_factor_panel(days, factor: VolumeMoneyRatioFactor | None = None) -> pd.DataFrame:
    """把逐日 (date, volume_df, money_df) 汇总成 "日期 × 股票" 的因子原值面板 F。

    days: 可迭代对象，元素为 (date, volume DataFrame, money DataFrame)。
    返回 DataFrame，index=日期(升序)，columns=股票代码，值为因子原值 F（无效为 NaN）。
    """
    factor = factor or VolumeMoneyRatioFactor()
    rows = {}
    for date, volume, money in days:
        res = factor.process_single_day(volume, money)
        rows[pd.Timestamp(date)] = res["factor"]
    if not rows:
        return pd.DataFrame()
    panel = pd.DataFrame(rows).T.sort_index()
    panel.index.name = "date"
    panel.columns.name = "code"
    return panel


def rolling_signal(raw_panel: pd.DataFrame, window: int = 21) -> pd.DataFrame:
    """G = Mean_window(F) / Std_window(F)，逐股滚动（原文第四步低频化）。"""
    mean = raw_panel.rolling(window, min_periods=window).mean()
    std = raw_panel.rolling(window, min_periods=window).std()
    signal = mean / std.replace(0.0, np.nan)
    return signal.replace([np.inf, -np.inf], np.nan)