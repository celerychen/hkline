# -*- coding: utf-8 -*-
"""聪明钱 V5 复现的数据层。

提供两种数据来源：
  1. synthetic_market(...)：合成分钟量额面板，植入类"聪明钱"结构（公共 U 形成分量、
     个股 bump、bump 处随潜变量 alpha 凹陷的价格），用于在没有全市场真实分钟数据时
     端到端演示算法与评价管线的运行机制，并作为自测夹具。不下载任何外部数据。
     注意：合成数据不保证 V5 因子 IC 为正——SORTE 可能把个股 bump 并入共同成分，
     使噪声均价不稳定；其 IC/分层数值不代表原文真实回测效果，如实报告。
  2. load_npz_market(path)：真实数据适配接口。读取符合约定 schema 的 .npz，
     便于后续接入 baostock / 通达信 lc1 等真实分钟量额。

合成模型设计：
  - 潜变量 alpha_{d,i} 为 AR(1)，驱动未来收益（mu*alpha），故 alpha 本身是可预测
    收益的日频因子；随 MarketData.alpha 暴露，可作阳性对照走通用 IC 接口；
  - 分钟成交量 = 逐股规模 × (公共 U 形 + c*个体正 bump) × 噪声，bump 中心逐股随机；
  - 分钟价格在 bump 处按 alpha 凹陷（alpha>0 该处更便宜）；
  - 公共 U 形分钟形状保证量额联合频谱存在共同成分，供 SORTE 估计 K。

npz schema（真实数据）：
  volume   : (D, T, N) float，分钟成交量
  money    : (D, T, N) float，分钟成交额
  dates    : (D,)  datetime64 或字符串
  codes    : (N,)  str
  close    : (D, N) float，日收盘（复权）
  cap      : (D, N) float，市值（可选，缺省用 close 代替）
  industry : (N,)  str/int（可选，缺省单一行业）
"""
from __future__ import annotations

from dataclasses import dataclass, field
from typing import Iterator, Optional, Tuple

import numpy as np
import pandas as pd


@dataclass
class MarketData:
    """一份可供因子计算与评价的市场数据快照。"""

    dates: pd.DatetimeIndex
    codes: pd.Index
    close: pd.DataFrame                 # 日期 × 股票 复权收盘
    cap: pd.DataFrame                   # 日期 × 股票 市值
    industry: pd.Series                 # 股票 -> 行业标签
    _volume: np.ndarray = field(repr=False)   # (D, T, N)
    _money: np.ndarray = field(repr=False)    # (D, T, N)
    alpha: Optional[np.ndarray] = field(default=None, repr=False)  # (D, N) 潜变量，仅作对照因子
    minutes: Optional[list] = field(default=None, repr=False)  # (T,) 分钟网格标签（HHMM）

    def iter_days(self) -> Iterator[Tuple[pd.Timestamp, pd.DataFrame, pd.DataFrame]]:
        """逐日 yield (date, 分钟×股票 volume, 分钟×股票 money)。"""
        minute_index = pd.RangeIndex(self._volume.shape[1], name="minute")
        for d, date in enumerate(self.dates):
            vol = pd.DataFrame(self._volume[d], index=minute_index, columns=self.codes)
            mon = pd.DataFrame(self._money[d], index=minute_index, columns=self.codes)
            yield date, vol, mon


def synthetic_market(
    days: int = 504,
    stocks: int = 80,
    minutes: int = 240,
    seed: int = 42,
    start: str = "2018-01-02",
    n_industries: int = 8,
    rho: float = 0.9,
    mu: float = 0.0016,
    sigma: float = 0.02,
    c_tilt: float = 1.5,
    vol_noise: float = 0.02,
) -> MarketData:
    """生成植入聪明钱信号的合成分钟量额市场。"""
    rng = np.random.default_rng(seed)
    dates = pd.bdate_range(start, periods=days, name="date")
    codes = pd.Index([f"{i:06d}" for i in range(stocks)], name="code")

    # 静态属性：股本 / 行业 / 初始价
    shares = rng.lognormal(mean=19.0, sigma=0.7, size=stocks)
    industry = pd.Series(rng.integers(0, n_industries, size=stocks), index=codes)
    p0 = rng.uniform(5, 60, size=stocks)

    # 潜变量 alpha：AR(1)，(D, N)
    alpha = np.empty((days, stocks))
    alpha[0] = rng.normal(0, 1, stocks)
    innov = rng.normal(0, 1, (days, stocks))
    for d in range(1, days):
        alpha[d] = rho * alpha[d - 1] + np.sqrt(1 - rho ** 2) * innov[d]
    alpha = np.clip(alpha, -3, 3)

    # 日收益：r_{d+1} = mu*alpha_d + sigma*eps  => alpha_d 预测未来收益
    eps = rng.normal(0, 1, (days, stocks))
    ret = np.empty((days, stocks))
    ret[0] = sigma * eps[0]
    ret[1:] = mu * alpha[:-1] + sigma * eps[1:]
    close = p0[None, :] * np.exp(np.cumsum(ret, axis=0))
    close_df = pd.DataFrame(close, index=dates, columns=codes)
    # 市值用外生价格路径（不含 alpha 收益），避免中性化时对数市值成为 alpha 代理而抹掉信号
    cap_ret = sigma * rng.normal(0, 1, (days, stocks))
    cap_price = p0[None, :] * np.exp(np.cumsum(cap_ret, axis=0))
    cap_df = pd.DataFrame(cap_price * shares[None, :], index=dates, columns=codes)

    # 公共 U 形分钟成交量形状
    t = np.linspace(0.0, 1.0, minutes)
    common_shape = 1.0 + 0.9 * (2 * t - 1) ** 2          # (T,)
    base_scale = shares * 1e-4                            # 逐股规模 (N,)

    volume = np.empty((days, minutes, stocks))
    money = np.empty((days, minutes, stocks))
    bump_width = 0.05
    dip_depth = 0.05
    for d in range(days):
        a_d = alpha[d]                                    # (N,)
        open_p = close[d - 1] if d > 0 else p0
        # bump 中心逐股随机（与 alpha 无关 => 个体特异 => 留在噪声）
        mu = rng.integers(0, minutes, size=stocks)        # (N,)
        gauss = np.exp(-0.5 * ((t[:, None] - mu[None, :] / max(minutes - 1, 1)) / bump_width) ** 2)
        # 价格：在 bump 处按 alpha 凹陷（alpha>0 该处更便宜），其余为个体微小游走
        wiggle = rng.normal(0, 0.001, (minutes, stocks)).cumsum(axis=0)
        p = open_p[None, :] * (1.0 - dip_depth * np.tanh(a_d)[None, :] * gauss + wiggle)
        noise = rng.lognormal(0, vol_noise, (minutes, stocks))
        # 成交量：公共 U 形 + 逐股正 bump（净量稳健为正）
        v = base_scale[None, :] * (common_shape[:, None] + c_tilt * gauss) * noise
        volume[d] = v
        money[d] = v * p

    return MarketData(
        dates=dates, codes=codes, close=close_df, cap=cap_df, industry=industry,
        _volume=volume, _money=money, alpha=alpha,
    )


def load_npz_market(path: str) -> MarketData:
    """从约定 schema 的 .npz 读取真实分钟量额市场（见模块 docstring）。"""
    with np.load(path, allow_pickle=False) as z:
        volume = np.asarray(z["volume"], dtype=np.float64)
        money = np.asarray(z["money"], dtype=np.float64)
        dates = pd.DatetimeIndex(pd.to_datetime(z["dates"]), name="date")
        codes = pd.Index(np.asarray(z["codes"]).astype(str), name="code")
        close = pd.DataFrame(np.asarray(z["close"], dtype=np.float64), index=dates, columns=codes)
        if "cap" in z:
            cap = pd.DataFrame(np.asarray(z["cap"], dtype=np.float64), index=dates, columns=codes)
        else:
            cap = close.copy()
        if "industry" in z:
            industry = pd.Series(np.asarray(z["industry"]), index=codes)
        else:
            industry = pd.Series(0, index=codes)
    return MarketData(
        dates=dates, codes=codes, close=close, cap=cap, industry=industry,
        _volume=volume, _money=money,
    )


# ---------------------------------------------------------------------- #
# 真实数据源 2：本地通达信 lc1 一分钟线（vipdoc/*/minline/*.lc1）
# ---------------------------------------------------------------------- #
_LC1_DTYPE = np.dtype([
    ("date", "<u2"), ("time", "<u2"),
    ("open", "<f4"), ("high", "<f4"), ("low", "<f4"), ("close", "<f4"),
    ("amount", "<f4"), ("vol", "<u4"), ("_res", "<u4"),
])


def _decode_tdx_date(x: np.ndarray) -> np.ndarray:
    """lc1 日期 uint16 -> yyyymmdd：年=x//2048+2004，月=(x%2048)//100，日=(x%2048)%100。"""
    return (x // 2048 + 2004) * 10000 + ((x % 2048) // 100) * 100 + (x % 2048) % 100


def _code_to_symbol(code: str) -> str:
    """sh600000 -> 600000.XSHG；sz000001 -> 000001.XSHE（网盘 parquet 深市后缀为 XSHE）。"""
    return code[2:] + (".XSHG" if code.startswith("sh") else ".XSHE")


def _lc1_frames(root, n_sh, n_sz, sh_prefix, sz_prefix):
    """读取 lc1 -> {code: DataFrame(ymd, time=HHMM, close, vol, amt)}。"""
    import os

    frames = {}
    for mkt, prefix, n in (("sh", sh_prefix, n_sh), ("sz", sz_prefix, n_sz)):
        d = os.path.join(root, mkt, "minline")
        names = sorted(f for f in os.listdir(d) if f.startswith(prefix) and f.endswith(".lc1"))
        for f in names[:n]:
            a = np.fromfile(os.path.join(d, f), dtype=_LC1_DTYPE)
            if a.size == 0:
                continue
            t = a["time"].astype(np.int64)
            frames[f[:8]] = pd.DataFrame({
                "ymd": _decode_tdx_date(a["date"].astype(np.int64)),
                "time": (t // 60) * 100 + (t % 60),   # HH*60+MM -> HHMM，与 parquet 口径一致
                "close": a["close"].astype(np.float64),
                "vol": a["vol"].astype(np.float64),
                "amt": a["amount"].astype(np.float64),
            })
    return frames


def _load_parquet_frames(parquet_dir, codes, years=("2026",)):
    """读取网盘 1 分钟 parquet -> {code: DataFrame(ymd, time=HHMM, close, vol, amt)}。

    口径对齐 lc1：把 09:30 首分钟的量额折叠进 09:31（close 取 09:31）。
    """
    import os
    import datetime
    import pyarrow.parquet as pq

    tz = datetime.timezone(datetime.timedelta(hours=8))
    syms = [_code_to_symbol(c) for c in codes]
    sym2code = {s: c for s, c in zip(syms, codes)}

    files = []
    for y in years:
        if y == "2026":
            files += [f for f in sorted(os.listdir(parquet_dir))
                      if f.startswith("2026-") and f.endswith(".parquet")]
        else:
            p = os.path.join(parquet_dir, f"{y}.parquet")
            if os.path.exists(p):
                files.append(f"{y}.parquet")

    frames = {c: [] for c in codes}
    for fn in files:
        tbl = pq.read_table(
            os.path.join(parquet_dir, fn),
            columns=["ts", "symbol", "close", "volume", "amount"],
            filters=[("symbol", "in", syms)],
        ).to_pandas()
        if tbl.empty:
            continue
        dt = pd.to_datetime(tbl["ts"], unit="ms", utc=True).dt.tz_convert(tz)
        tbl = tbl.assign(
            ymd=(dt.dt.year * 10000 + dt.dt.month * 100 + dt.dt.day).to_numpy(),
            time=(dt.dt.hour * 100 + dt.dt.minute).to_numpy(),
            code=tbl["symbol"].map(sym2code).to_numpy(),
        )
        # 折叠 09:30 -> 09:31（量额求和，close 取 09:31）
        tbl.loc[tbl["time"] == 930, "time"] = 931
        tbl = tbl.sort_values("ts")
        g = tbl.groupby(["code", "ymd", "time"], as_index=False).agg(
            vol=("volume", "sum"), amt=("amount", "sum"), close=("close", "last"),
        )
        for code, sub in g.groupby("code"):
            frames[code].append(sub[["ymd", "time", "close", "vol", "amt"]])
    return {c: pd.concat(v, ignore_index=True) for c, v in frames.items() if v}


def load_tdx_minline(
    root: str = "C:/new_tdx64/vipdoc",
    n_sh: int = 120,
    n_sz: int = 80,
    sh_prefix: str = "sh60",
    sz_prefix: str = "sz00",
    parquet_dir: Optional[str] = None,
    parquet_years: Tuple[str, ...] = ("2026",),
) -> MarketData:
    """读取本地通达信 lc1 一分钟量额，组装真实分钟面板。

    lc1 仅保留最近约数十个交易日；若给 parquet_dir（网盘 1 分钟 parquet），
    则把其中 lc1 未覆盖的交易日并入（重叠日以 lc1 为准），扩展样本长度。
    lc1 不含市值/行业，故 cap 置 1（等权）、industry 置常数（中性化退化为截面去均值）。
    """
    frames = _lc1_frames(root, n_sh, n_sz, sh_prefix, sz_prefix)
    if not frames:
        raise FileNotFoundError(f"no lc1 files under {root}")
    if parquet_dir:
        pq_frames = _load_parquet_frames(parquet_dir, sorted(frames), parquet_years)
        for code, pdf in pq_frames.items():
            lc = frames[code]
            keep = ~pdf["ymd"].isin(set(lc["ymd"]))
            frames[code] = pd.concat([lc, pdf[keep]], ignore_index=True)
    codes = pd.Index(sorted(frames), name="code")

    all_times = sorted(set().union(*[set(df["time"]) for df in frames.values()]))
    tpos = {t: i for i, t in enumerate(all_times)}
    all_days = sorted(set().union(*[set(df["ymd"]) for df in frames.values()]))
    dpos = {d: i for i, d in enumerate(all_days)}
    D, T, N = len(all_days), len(all_times), len(codes)

    volume = np.zeros((D, T, N))
    money = np.zeros((D, T, N))
    close = np.full((D, N), np.nan)
    for j, c in enumerate(codes):
        df = frames[c]
        di = df["ymd"].map(dpos).to_numpy()
        ti = df["time"].map(tpos).to_numpy()
        volume[di, ti, j] = df["vol"].to_numpy()
        money[di, ti, j] = df["amt"].to_numpy()
        last = df.sort_values(["ymd", "time"]).groupby("ymd").tail(1)
        for ymd, cl in zip(last["ymd"], last["close"]):
            close[dpos[ymd], j] = cl

    dates = pd.DatetimeIndex([pd.Timestamp(str(d)) for d in all_days], name="date")
    close_df = pd.DataFrame(close, index=dates, columns=codes)
    cap_df = pd.DataFrame(1.0, index=dates, columns=codes)
    industry = pd.Series(0, index=codes)
    return MarketData(
        dates=dates, codes=codes, close=close_df, cap=cap_df, industry=industry,
        _volume=volume, _money=money, minutes=all_times,
    )