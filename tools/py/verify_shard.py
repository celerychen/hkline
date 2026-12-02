# 校验按票分片 vs 原始归档：抽样若干天，逐字段对比（含 0930→0931 折叠）
import sys
import pyarrow.parquet as pq
import pyarrow.compute as pc
import pandas as pd

SRC = r"D:\BaiduNetdiskDownload\1min"
OUT = r"D:\BaiduNetdiskDownload\1min_by_symbol"
SYM = sys.argv[1] if len(sys.argv) > 1 else "000001.XSHE"
SHARD = sys.argv[2] if len(sys.argv) > 2 else "shard_000.parquet"

# 抽样日：覆盖 symbol-sorted 年文件 / time-sorted 年文件 / tdx 240 月文件
DAYS = ["2011-01-04", "2015-06-08", "2019-06-03", "2020-03-02",
        "2022-03-01", "2024-10-08", "2026-01-05", "2026-09-01",
        "2026-10-09", "2026-11-10"]

def day_of(ts_ms):
    return pd.to_datetime(ts_ms + 8 * 3600 * 1000, unit="ms").strftime("%Y-%m-%d")

def src_file(day):
    y, m, _ = day.split("-")
    if y == "2026":
        return f"{SRC}\\2026-{m}.parquet"
    return f"{SRC}\\{y}.parquet"

def fold(df):
    """0930 折进 0931（full OHLC），返回按 time 排序的 DataFrame"""
    df = df.copy()
    t = pd.to_datetime(df["ts"] + 8 * 3600 * 1000, unit="ms")
    df["hm"] = t.dt.hour * 100 + t.dt.minute
    df["day"] = t.dt.strftime("%Y%m%d")
    df = df.sort_values("ts").reset_index(drop=True)
    keep = []
    i = 0
    n = len(df)
    while i < n:
        r = df.iloc[i]
        if r["hm"] == 930 and i + 1 < n:
            nxt = df.iloc[i + 1]
            if nxt["day"] == r["day"] and nxt["hm"] == 931:
                m = nxt.copy()
                m["open"] = r["open"]
                m["high"] = max(r["high"], nxt["high"])
                m["low"] = min(r["low"], nxt["low"])
                m["volume"] = r["volume"] + nxt["volume"]
                m["amount"] = r["amount"] + nxt["amount"]
                keep.append(m)
                i += 2
                continue
        keep.append(r)
        i += 1
    return pd.DataFrame(keep)

def load_day(path, day):
    pf = pq.ParquetFile(path)
    lo = pd.Timestamp(day + " 00:00:00").value // 10**6 - 8 * 3600 * 1000
    hi = lo + 86400 * 1000
    tables = []
    for rg in range(pf.metadata.num_row_groups):
        st = pf.metadata.row_group(rg).column(1).statistics
        if st is not None and st.has_min_max:
            if SYM < st.min or SYM > st.max:
                continue
        t = pf.read_row_group(rg, columns=["ts", "symbol", "open", "high", "low", "close", "volume", "amount"])
        t = t.filter(pc.and_(pc.equal(t["symbol"], SYM),
                             pc.and_(pc.greater_equal(t["ts"], lo), pc.less(t["ts"], hi))))
        if t.num_rows:
            tables.append(t)
    if not tables:
        return None
    import pyarrow as pa
    return pa.concat_tables(tables).to_pandas()

# 读分片中该票全部数据
shard = pq.read_table(f"{OUT}\\{SHARD}").filter(pc.equal(pc.field("symbol"), SYM)).to_pandas()
shard["day"] = [day_of(x) for x in shard["ts"]]
print(f"shard rows for {SYM}: {len(shard)}")

bad = 0
for day in DAYS:
    orig = load_day(src_file(day), day)
    if orig is None or orig.empty:
        print(f"{day}: ORIG MISSING (skip)")
        continue
    of = fold(orig).reset_index(drop=True)
    sf = shard[shard["day"] == day].sort_values("ts").reset_index(drop=True)
    # 分片已是落盘折叠后的 240 根：直接与原始折叠结果逐字段对比
    diffs = []
    if len(of) != len(sf):
        diffs.append(f"count {len(of)} vs {len(sf)}")
    else:
        for col in ["ts", "open", "high", "low", "close", "volume", "amount"]:
            a, b = of[col].values, sf[col].values
            eq = (abs(a - b) < 1e-9).all() if col in ("open", "high", "low", "close") else (a == b).all()
            if not eq:
                diffs.append(col)
    hm = pd.to_datetime(orig["ts"] + 8 * 3600 * 1000, unit="ms")
    has930 = int(((hm.dt.hour * 100 + hm.dt.minute) == 930).sum())
    shard930 = int((shard.loc[shard["day"] == day, "ts"] % 86400000 // 60000 == (570 - 480) % 1440).sum())
    if shard930:
        diffs.append(f"shard_has_0930={shard930}")
    if diffs:
        print(f"{day}: MISMATCH {diffs} (orig rows={len(orig)} has930={has930})")
        bad += 1
    else:
        print(f"{day}: OK bars={len(sf)} orig_rows={len(orig)} has930={has930}")
print("RESULT:", "FAIL" if bad else "PASS")