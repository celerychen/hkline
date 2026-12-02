# -*- coding: utf-8 -*-
"""把通达信 vipdoc 的 1 分钟 lc1 转成与网盘档案同 schema 的按月 parquet。

策略：只补缺失月——目标目录已存在的 YYYY-MM.parquet 一律跳过，绝不覆盖。
schema 对齐 D:/BaiduNetdiskDownload/1min 现有档案：
  ts(int64, UTC 毫秒), symbol(str), open/high/low/close/volume/amount(double),
  source(str="tdx_lc1"), ingested_at(int64)
lc1 为 240 根/日（无 09:30），原样保留，不补首分钟。

用法：
  python lc1_to_parquet.py --dry-run        # 只报告将写/跳过的月份与行数
  python lc1_to_parquet.py                  # 实际转换 + 自动校验
"""
from __future__ import annotations

import argparse
import datetime
import glob
import os
import time

import numpy as np
import pandas as pd
import pyarrow as pa
import pyarrow.parquet as pq

from data import _LC1_DTYPE, _decode_tdx_date, _code_to_symbol

TZ8 = datetime.timezone(datetime.timedelta(hours=8))
SOURCE = "tdx_lc1"
SCHEMA = pa.schema([
    ("ts", pa.int64()),
    ("symbol", pa.string()),
    ("open", pa.float64()),
    ("high", pa.float64()),
    ("low", pa.float64()),
    ("close", pa.float64()),
    ("volume", pa.float64()),
    ("amount", pa.float64()),
    ("source", pa.string()),
    ("ingested_at", pa.int64()),
])


def _month_str(yyyymm: int) -> str:
    return f"{yyyymm // 100}-{yyyymm % 100:02d}"


def _file_month_tables(path: str, sym: str, ingest_ms: int):
    """读一个 lc1，按月份 yield (YYYY-MM, pa.Table)。"""
    a = np.fromfile(path, dtype=_LC1_DTYPE)
    if a.size == 0:
        return
    ymd = _decode_tdx_date(a["date"].astype(np.int64))
    t = a["time"].astype(np.int64)
    ts = pd.to_datetime({
        "year": ymd // 10000, "month": (ymd // 100) % 100, "day": ymd % 100,
        "hour": t // 60, "minute": t % 60,
    }).dt.tz_localize(TZ8).astype("int64") // 1_000_000
    ts = ts.to_numpy(dtype=np.int64)
    o = a["open"].astype(np.float64)
    h = a["high"].astype(np.float64)
    l = a["low"].astype(np.float64)
    c = a["close"].astype(np.float64)
    v = a["vol"].astype(np.float64)
    am = a["amount"].astype(np.float64)
    mk = ymd // 100
    for m in np.unique(mk):
        idx = np.where(mk == m)[0]
        n = idx.size
        tbl = pa.table({
            "ts": pa.array(ts[idx], type=pa.int64()),
            "symbol": pa.array([sym] * n, type=pa.string()),
            "open": pa.array(o[idx], type=pa.float64()),
            "high": pa.array(h[idx], type=pa.float64()),
            "low": pa.array(l[idx], type=pa.float64()),
            "close": pa.array(c[idx], type=pa.float64()),
            "volume": pa.array(v[idx], type=pa.float64()),
            "amount": pa.array(am[idx], type=pa.float64()),
            "source": pa.array([SOURCE] * n, type=pa.string()),
            "ingested_at": pa.array(np.full(n, ingest_ms, dtype=np.int64), type=pa.int64()),
        }, schema=SCHEMA)
        yield _month_str(int(m)), tbl


def _existing_stems(out: str) -> set:
    if not os.path.isdir(out):
        return set()
    return {f[:-len(".parquet")] for f in os.listdir(out) if f.endswith(".parquet")}


def convert(root: str, out: str, markets, rg_rows: int, dry_run: bool):
    existing = _existing_stems(out)
    ingest_ms = int(time.time() * 1000)
    os.makedirs(out, exist_ok=True)

    files = []
    for mkt in markets:
        files += sorted(glob.glob(os.path.join(root, mkt, "minline", "*.lc1")))
    print(f"扫描 {len(files)} 个 lc1（markets={markets}）；目标已存在 {len(existing)} 个 parquet")

    buffers, bufrows, writers, tmp_paths, counts = {}, {}, {}, {}, {}
    skipped = {}

    def flush(ms):
        tbl = pa.concat_tables(buffers[ms])
        writers[ms].write_table(tbl, row_group_size=rg_rows)
        counts[ms] = counts.get(ms, 0) + tbl.num_rows
        buffers[ms], bufrows[ms] = [], 0

    t0 = time.time()
    for i, f in enumerate(files):
        sym = _code_to_symbol(os.path.basename(f)[:8])
        for ms, tbl in _file_month_tables(f, sym, ingest_ms):
            if ms in existing:
                skipped[ms] = skipped.get(ms, 0) + tbl.num_rows
                continue
            if dry_run:
                counts[ms] = counts.get(ms, 0) + tbl.num_rows
                continue
            if ms not in writers:
                tmp = os.path.join(out, ms + ".parquet.tmp")
                writers[ms] = pq.ParquetWriter(
                    tmp, SCHEMA, compression="zstd", use_dictionary=True,
                    write_statistics=True, version="2.6",
                )
                tmp_paths[ms] = tmp
                buffers[ms], bufrows[ms] = [], 0
            buffers[ms].append(tbl)
            bufrows[ms] += tbl.num_rows
            if bufrows[ms] >= rg_rows:
                flush(ms)
        if (i + 1) % 1000 == 0:
            print(f"  ...{i + 1}/{len(files)} 文件  ({time.time() - t0:.1f}s)")

    if not dry_run:
        for ms in list(writers):
            if bufrows[ms] > 0:
                flush(ms)
            writers[ms].close()
            os.replace(tmp_paths[ms], os.path.join(out, ms + ".parquet"))

    print("\n=== 结果 ===")
    print("跳过（已存在，零改动）:")
    for ms in sorted(skipped):
        print(f"  {ms}: {skipped[ms]:,} 行")
    action = "将写入" if dry_run else "已写入"
    print(f"{action}（缺失月）:")
    for ms in sorted(counts):
        if dry_run:
            print(f"  {ms}: {counts[ms]:,} 行")
        else:
            p = os.path.join(out, ms + ".parquet")
            print(f"  {ms}: {counts[ms]:,} 行  {os.path.getsize(p) / 1e9:.3f} GB  -> {p}")
    print(f"耗时 {time.time() - t0:.1f}s")
    return sorted(counts) if not dry_run else []


def verify(root: str, out: str, months, sample_codes):
    """读回新 parquet，与 lc1 逐值比对（ts 墙钟 + OHLCV/amount）。"""
    print("\n=== 校验 ===")
    if not months:
        print("无新写月份，跳过校验")
        return True
    # schema 一致性
    arch = pq.ParquetFile(os.path.join(out, sorted(_existing_stems(out))[0] + ".parquet")).schema_arrow
    new = pq.ParquetFile(os.path.join(out, months[0] + ".parquet")).schema_arrow
    same_schema = [(f.name, str(f.type)) for f in arch] == [(f.name, str(f.type)) for f in new]
    print(f"schema 与档案一致: {same_schema}")

    month_set = set(months)
    ok = True
    files = sorted(glob.glob(os.path.join(out, "*.parquet")))
    files = [f for f in files if os.path.basename(f)[:-len(".parquet")] in month_set]
    sample_syms = [_code_to_symbol(c) for c in sample_codes]
    pq_frames = {}
    for f in files:
        tbl = pq.read_table(
            f, columns=["ts", "symbol", "close", "volume", "amount"],
            filters=[("symbol", "in", sample_syms)],
        ).to_pandas()
        if tbl.empty:
            continue
        dt = pd.to_datetime(tbl["ts"], unit="ms", utc=True).dt.tz_convert(TZ8)
        tbl = tbl.assign(
            ymd=(dt.dt.year * 10000 + dt.dt.month * 100 + dt.dt.day).to_numpy(),
            time=(dt.dt.hour * 100 + dt.dt.minute).to_numpy(),
        )
        for sym, sub in tbl.groupby("symbol"):
            pq_frames.setdefault(sym, []).append(sub[["ymd", "time", "close", "volume", "amount"]])
    pq_frames = {s: pd.concat(v, ignore_index=True) for s, v in pq_frames.items()}

    for code in sample_codes:
        mkt = code[:2]
        path = os.path.join(root, mkt, "minline", code + ".lc1")
        if not os.path.exists(path):
            print(f"  {code}: lc1 不存在，跳过")
            continue
        a = np.fromfile(path, dtype=_LC1_DTYPE)
        ymd = _decode_tdx_date(a["date"].astype(np.int64))
        t = a["time"].astype(np.int64)
        lc = pd.DataFrame({
            "ymd": ymd, "time": (t // 60) * 100 + (t % 60),
            "close": a["close"].astype(np.float64),
            "volume": a["vol"].astype(np.float64),
            "amount": a["amount"].astype(np.float64),
        })
        lc["month"] = lc["ymd"].map(lambda d: f"{d // 10000}-{(d // 100) % 100:02d}")
        lc = lc[lc["month"].isin(month_set)].drop(columns="month")
        sym = _code_to_symbol(code)
        if sym not in pq_frames:
            print(f"  {code}: 新 parquet 无该 symbol（该月无数据？）")
            continue
        p = pq_frames[sym]
        m = lc.merge(p, on=["ymd", "time"], suffixes=("_lc1", "_pq"), how="outer", indicator=True)
        both = (m["_merge"] == "both").sum()
        only_lc = (m["_merge"] == "left_only").sum()
        only_pq = (m["_merge"] == "right_only").sum()
        bad = 0
        for col in ["close", "volume", "amount"]:
            bad += int((m[f"{col}_lc1"] != m[f"{col}_pq"]).sum())
        status = "IDENTICAL" if (only_lc == 0 and only_pq == 0 and bad == 0) else "MISMATCH"
        if status != "IDENTICAL":
            ok = False
        print(f"  {code} ({sym}): lc1={len(lc)} pq={len(p)} 交集={both} "
              f"仅lc1={only_lc} 仅pq={only_pq} 值不等={bad}  -> {status}")
    print(f"校验总体: {'PASS' if ok and same_schema else 'FAIL'}")
    return ok and same_schema


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default="C:/new_tdx64/vipdoc")
    ap.add_argument("--out", default="D:/BaiduNetdiskDownload/1min")
    ap.add_argument("--markets", default="sh,sz")
    ap.add_argument("--row-group-rows", type=int, default=1_000_000)
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--no-verify", action="store_true")
    ap.add_argument("--sample", default="sh600000,sh600519,sz000001,sz000002,sh601318")
    args = ap.parse_args()
    markets = [m.strip() for m in args.markets.split(",") if m.strip()]
    written = convert(args.root, args.out, markets, args.row_group_rows, args.dry_run)
    if written and not args.no_verify:
        verify(args.root, args.out, written, [c.strip() for c in args.sample.split(",") if c.strip()])


if __name__ == "__main__":
    main()