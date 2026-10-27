#!/usr/bin/env python3
"""提取固定真实样本：贵州茅台(sh600519) 最近 600 个交易日的日线 BFQ 数据，
含 date/open/high/low/close/volume/amount，写 cpp/data/sample.csv。
使用项目官方解析入口 tdx_source.parse_day_file（含 amount）。"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))  # 加入 hqaiquant 根，便于 import backend

from backend.core.tdx_source import parse_day_file, get_config

CODE = "sh600519"
N = 600


def main():
    root = get_config().get("vipdoc_root")
    print(f"vipdoc_root = {root}")
    df = parse_day_file(CODE, root)
    if df is None or df.empty:
        raise SystemExit(f"[extract] parse_day_file 返回空：{CODE} @ {root}")
    df = df.tail(N).reset_index()
    df["date"] = df["date"].dt.strftime("%Y-%m-%d")
    os.makedirs(os.path.join(HERE, "data"), exist_ok=True)
    cols = ["date", "open", "high", "low", "close", "volume", "amount"]
    out = os.path.join(HERE, "data", "sample.csv")
    df[cols].to_csv(out, index=False)
    print(f"[extract] rows={len(df)} -> {out}")


if __name__ == "__main__":
    main()
