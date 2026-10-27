#!/usr/bin/env python3
"""用 tdx2026 跑现有 Python 指标，在 cpp/data/sample.csv 上产出基准 cpp/baseline/<NAME>.csv。
基准即 C++ 实现的验收依据（与前端 getParams 默认参数一致）。CHAN 不纳入 C++ 范围，跳过。"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))

import pandas as pd
from backend.core.indicators import IndicatorRegistry

SAMPLE = os.path.join(HERE, "data", "sample.csv")
OUTDIR = os.path.join(HERE, "baseline")

# 与前端 getParams 默认参数一致
DEFAULTS = {
    "ATR": {"period": 14},
    "MA": {"periods": [5, 10, 20, 30, 60]},
    "EMA": {"periods": [5, 10, 20, 30, 60]},
    "IIR": {"periods": [5, 10, 20, 30, 60], "beta": 0.25},
    "ONE_EURO": {"periods": [5, 10, 20, 30, 60], "beta": 0.05},
    "JMA": {"periods": [7, 14, 28], "phase": 0},
    "MACD": {"fast": 12, "slow": 26, "signal": 9, "ma_type": "EMA", "atr_norm": False},
    "MA_SLOPE": {"periods": [5, 10, 20, 30, 60], "ma_type": "MA", "beta": 0.25},
    "RSI": {"periods": [5, 10, 20, 30, 60]},
    "BOLL": {"period": 20, "std_dev": 2},
    "KDJ": {"period": 9},
    "VOL": {"periods": [5, 10, 20, 30, 60]},
    "RSRS": {"N": 18, "M": 600},
    "YZ_VOLATILITY": {"window": 20, "annualize": False},
    "CHOP": {"window": 14, "ma_type": "MA", "ma_period": 9},
    "DMX": {"window": 14, "ma_type": "EMA"},
    "DONCHIAN": {"window": 20},
    "MA_INVERSE": {"ma_type": "MA", "N": 20, "M": 60, "dist": "GAUSS", "smooth": "JMA"},
    "ZIGZAG": {"depth": 12, "deviation": 5, "backstep": 3},
    "SUPERTREND": {"atr_period": 10, "multiplier": 3.0},
}


def main():
    sample = pd.read_csv(SAMPLE)
    sample["date"] = sample["date"].astype(str)
    os.makedirs(OUTDIR, exist_ok=True)
    for name, params in DEFAULTS.items():
        try:
            res = IndicatorRegistry.create(name, sample.copy(), params)
            cols = ["date"] + [c for c in res.columns if c != "date"]
            res = res[cols]
            res.to_csv(os.path.join(OUTDIR, f"{name}.csv"), index=False)
            print(f"OK   {name:12s} shape={res.shape} cols={list(res.columns)}")
        except Exception as e:  # noqa
            print(f"FAIL {name:12s} {type(e).__name__}: {e}")


if __name__ == "__main__":
    main()
