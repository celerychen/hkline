# -*- coding: utf-8 -*-
"""恒等校验：load_tdx_minline 产出的面板在 lc1 覆盖区间内必须与 lc1 原始值完全相等。

用一套独立于 data.py 的解析代码重读 lc1（不复用加载器），再与合并后面板逐值比对：
  - volume / money / close 在 lc1 覆盖的交易日上 max abs diff 必须为 0；
  - 重叠日（lc1 与 parquet 都有）确认取自 lc1；
  - parquet 独有日（lc1 无）单独计数，这部分无法与 TDX 比对，仅报告数量。
只读。用法：python src/py/verify_identity.py [--max-codes 20]
"""
from __future__ import annotations

import argparse
import os

import numpy as np
import pandas as pd

import data as data_mod

HERE = os.path.dirname(os.path.abspath(__file__))
DT = np.dtype([('date', '<u2'), ('time', '<u2'), ('open', '<f4'), ('high', '<f4'),
               ('low', '<f4'), ('close', '<f4'), ('amount', '<f4'), ('vol', '<u4'),
               ('res', '<u4')])


def raw_lc1(code: str, root: str):
    """独立解析单只 lc1 -> DataFrame(ymd, hhmm, close, vol, amt)。"""
    mkt = code[:2]
    p = os.path.join(root, mkt, "minline", f"{code}.lc1")
    a = np.fromfile(p, dtype=DT)
    d = a['date'].astype(np.int64)
    ymd = (d // 2048 + 2004) * 10000 + ((d % 2048) // 100) * 100 + (d % 2048) % 100
    t = a['time'].astype(np.int64)
    return pd.DataFrame({
        'ymd': ymd, 'hhmm': (t // 60) * 100 + (t % 60),
        'close': a['close'].astype(np.float64),
        'vol': a['vol'].astype(np.float64),
        'amt': a['amount'].astype(np.float64),
    })


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument('--tdx-root', default='C:/new_tdx64/vipdoc')
    ap.add_argument('--parquet-dir', default='D:/BaiduNetdiskDownload/1分钟')
    ap.add_argument('--n-sh', type=int, default=120)
    ap.add_argument('--n-sz', type=int, default=80)
    ap.add_argument('--max-codes', type=int, default=20)
    args = ap.parse_args()

    lc1 = data_mod._lc1_frames(args.tdx_root, args.n_sh, args.n_sz, 'sh60', 'sz00')
    codes = sorted(lc1)[: args.max_codes]
    market = data_mod.load_tdx_minline(
        args.tdx_root, args.n_sh, args.n_sz,
        parquet_dir=(args.parquet_dir or None), parquet_years=('2026',),
    )
    ymd_of_date = {ts: int(ts.strftime('%Y%m%d')) for ts in market.dates}
    lc1_days = set()
    for c in codes:
        lc1_days |= set(lc1[c]['ymd'])

    worst = {'volume': 0.0, 'money': 0.0, 'close': 0.0}
    n_bars = 0
    n_pq_only_days = 0
    for c in codes:
        raw = raw_lc1(c, args.tdx_root)
        j = market.codes.get_loc(c)
        for d, ts in enumerate(market.dates):
            y = ymd_of_date[ts]
            in_lc1 = y in set(raw['ymd'])
            if not in_lc1:
                n_pq_only_days += 1
                continue
            sub = raw[raw['ymd'] == y]
            # 面板分钟列 = market.minutes（HHMM 网格）
            vol_panel = market._volume[d, :, j]
            mon_panel = market._money[d, :, j]
            grid = [int(x) for x in market.minutes]
            pos = {g: i for i, g in enumerate(grid)}
            for hhmm, v, m_ in zip(sub['hhmm'], sub['vol'], sub['amt']):
                i = pos[hhmm]
                worst['volume'] = max(worst['volume'], abs(vol_panel[i] - v))
                worst['money'] = max(worst['money'], abs(mon_panel[i] - m_))
                n_bars += 1
            # close = 当日最后一分钟
            last = sub.sort_values('hhmm').iloc[-1]
            worst['close'] = max(worst['close'], abs(market.close.iloc[d, j] - last['close']))
    print(f"校验股票 {len(codes)} 只；lc1 覆盖日内比对分钟条数 {n_bars}")
    print(f"max abs diff: volume={worst['volume']:.10f} money={worst['money']:.10f} close={worst['close']:.10f}")
    print(f"parquet 独有日（lc1 无、无法与 TDX 比对）股票-日计数 {n_pq_only_days}")
    ok = all(v == 0.0 for v in worst.values())
    print("IDENTICAL" if ok else "MISMATCH")
    return 0 if ok else 1


if __name__ == '__main__':
    raise SystemExit(main())
