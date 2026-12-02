# 按票重排 + 落盘折 240：每 100 票一个 parquet，含全部历史；每日 240 根（09:30 按完整 OHLC 折进 09:31）。
# 流式逐行组分桶（不全局排序：源文件按时间先后处理，每票天然按时间追加），内存峰值 ~每片数据量。
import os
import sys
import glob
import json
import time
import ctypes
import numpy as np
import pyarrow as pa
import pyarrow.parquet as pq
import pyarrow.compute as pc

SRC = r"D:\BaiduNetdiskDownload\1min"
OUT = r"D:\BaiduNetdiskDownload\1min_by_symbol"
SYMBOLS_JSON = r"C:\new_tdx64_reversed\tools\data\all_symbols.json"
SHARD_SIZE = 100
MIN_FREE_GIB = 10.0
ROW_GROUP_SIZE = 200000
DICT_COLS = ["symbol", "open", "high", "low", "close", "volume"]
COLS = ["ts", "symbol", "open", "high", "low", "close", "volume", "amount"]

OUT_SCHEMA = pa.schema([
    ("ts", pa.int64()),
    ("symbol", pa.string()),
    ("open", pa.float64()),
    ("high", pa.float64()),
    ("low", pa.float64()),
    ("close", pa.float64()),
    ("volume", pa.float64()),
    ("amount", pa.float64()),
])


def log(msg):
    print(msg, flush=True)


def free_gib():
    free = ctypes.c_ulonglong(0)
    ctypes.windll.kernel32.GetDiskFreeSpaceExW(OUT, None, None, ctypes.byref(free))
    return free.value / 2**30


def load_symbols():
    syms = json.load(open(SYMBOLS_JSON))
    syms = sorted(s for s in syms if s.endswith((".XSHG", ".XSHE")))
    return syms


def write_index(syms):
    with open(os.path.join(OUT, "index.txt"), "w", encoding="utf-8") as f:
        f.write("%d\n" % SHARD_SIZE)
        for s in syms:
            f.write(s + "\n")
    with open(os.path.join(OUT, "index.json"), "w", encoding="utf-8") as f:
        json.dump({"shard_size": SHARD_SIZE, "symbols": syms}, f, ensure_ascii=False)


def fold_0930(ts, o, h, l, c, v, a):
    """09:30 折进 09:31（open 取 0930 / high-low 取极值 / 量额相加），返回新数组组"""
    if len(ts) < 2:
        return ts, o, h, l, c, v, a
    mod = ((ts // 60000) + 480) % 1440          # 北京墙钟的分钟序号
    paired = np.zeros(len(ts), dtype=bool)
    paired[:-1] = (mod[:-1] == 570) & (mod[1:] == 571)   # 09:30 且下一行 09:31
    if not paired.any():
        return ts, o, h, l, c, v, a
    src_rows = np.nonzero(paired)[0]
    dst_rows = src_rows + 1
    o[dst_rows] = o[src_rows]
    h[dst_rows] = np.maximum(h[src_rows], h[dst_rows])
    l[dst_rows] = np.minimum(l[src_rows], l[dst_rows])
    v[dst_rows] += v[src_rows]
    a[dst_rows] += a[src_rows]
    keep = ~paired
    return ts[keep], o[keep], h[keep], l[keep], c[keep], v[keep], a[keep]


def process_shard(shard_idx, targets):
    path = os.path.join(OUT, "shard_%03d.parquet" % shard_idx)
    if os.path.exists(path):
        log("shard %03d skip (exists)" % shard_idx)
        return
    if free_gib() < MIN_FREE_GIB:
        log("ABORT: D free %.2f GiB < %.2f GiB threshold" % (free_gib(), MIN_FREE_GIB))
        sys.exit(1)

    nloc = len(targets)
    vec = pa.array(targets)
    lo_sym, hi_sym = targets[0], targets[-1]
    chunks = [[] for _ in range(nloc)]       # 每票 7 列的分块列表

    for fpath in SOURCE_FILES:
        pf = pq.ParquetFile(fpath)
        fields = pf.schema_arrow
        idx = [fields.get_field_index(n) for n in COLS]
        if min(idx) < 0:
            pf.close()
            log("ABORT: missing column in %s" % fpath)
            sys.exit(1)
        i_ts, i_sym, i_o, i_h, i_l, i_c, i_v, i_a = idx
        md = pf.metadata
        for rg in range(md.num_row_groups):
            st = None
            try:
                st = md.row_group(rg).column(i_sym).statistics
            except Exception:
                st = None
            if st is not None and st.has_min_max:
                if st.max < lo_sym or st.min > hi_sym:
                    continue
            tb = pf.read_row_group(rg, columns=COLS)
            sy = tb.column(1)
            if pa.types.is_dictionary(sy.type):
                sy = sy.cast(pa.string())
            codes = pc.index_in(sy, value_set=vec)
            codes = pc.fill_null(codes, -1).to_numpy(zero_copy_only=False)
            sel = np.nonzero(codes >= 0)[0]
            if sel.size == 0:
                continue
            cc = codes[sel]
            ts = tb.column(i_ts).to_numpy(zero_copy_only=False)
            o = tb.column(i_o).to_numpy(zero_copy_only=False)
            h = tb.column(i_h).to_numpy(zero_copy_only=False)
            l = tb.column(i_l).to_numpy(zero_copy_only=False)
            c = tb.column(i_c).to_numpy(zero_copy_only=False)
            v = tb.column(i_v).to_numpy(zero_copy_only=False)
            a = tb.column(i_a).to_numpy(zero_copy_only=False)
            order = np.argsort(cc, kind="stable")
            selo = sel[order]
            cco = cc[order]
            bounds = np.searchsorted(cco, np.arange(nloc + 1))
            for lid in range(nloc):
                s, e = bounds[lid], bounds[lid + 1]
                if e <= s:
                    continue
                r = selo[s:e]
                chunks[lid].append((ts[r], o[r], h[r], l[r], c[r], v[r], a[r]))
        pf.close()

    tmp = path + ".tmp"
    w = pq.ParquetWriter(tmp, OUT_SCHEMA, compression="zstd", compression_level=12,
                         use_dictionary=DICT_COLS,
                         column_encoding={"ts": "DELTA_BINARY_PACKED"})
    total = 0
    bad_days = 0
    bad_examples = []
    for lid, sym in enumerate(targets):
        if not chunks[lid]:
            continue
        arrs = [np.concatenate([x[k] for x in chunks[lid]]) for k in range(7)]
        chunks[lid] = []
        ts, o, h, l, c, v, a = arrs
        if len(ts) > 1 and np.any(ts[1:] < ts[:-1]):
            order = np.argsort(ts, kind="stable")
            ts, o, h, l, c, v, a = [x[order] for x in arrs]
        ts, o, h, l, c, v, a = fold_0930(ts, o, h, l, c, v, a)
        days, cnt = np.unique(ts // 86400000, return_counts=True)
        wrong = cnt != 240
        if wrong.any():
            bad_days += int(wrong.sum())
            if len(bad_examples) < 5:
                for d, n in zip(days[wrong][:3], cnt[wrong][:3]):
                    bad_examples.append("%s:%d" % (time.strftime('%Y-%m-%d', time.gmtime(int(d) * 86400)), int(n)))
        total += len(ts)
        n = len(ts)
        sarr = pa.array(np.full(n, sym, dtype=object), type=pa.string())
        tb = pa.table({
            "ts": pa.array(ts), "symbol": sarr,
            "open": pa.array(o), "high": pa.array(h), "low": pa.array(l),
            "close": pa.array(c), "volume": pa.array(v), "amount": pa.array(a),
        }, schema=OUT_SCHEMA)
        w.write_table(tb, row_group_size=ROW_GROUP_SIZE)
        del tb, arrs, ts, o, h, l, c, v, a
    w.close()
    os.replace(tmp, path)
    log("shard %03d [%s..%s] rows=%d bad_days=%d%s Dfree=%.2fGiB"
        % (shard_idx, targets[0], targets[-1], total, bad_days,
           (" e.g. " + ",".join(bad_examples)) if bad_examples else "", free_gib()))


def main():
    os.makedirs(OUT, exist_ok=True)
    syms = load_symbols()
    write_index(syms)
    nshard = (len(syms) + SHARD_SIZE - 1) // SHARD_SIZE
    log("symbols=%d shards=%d" % (len(syms), nshard))
    args = sys.argv[1:]
    start, end = 0, nshard
    if "--start" in args:
        start = int(args[args.index("--start") + 1])
    if "--end" in args:
        end = int(args[args.index("--end") + 1])
    t0 = time.time()
    for s in range(start, end):
        process_shard(s, syms[s * SHARD_SIZE:(s + 1) * SHARD_SIZE])
    log("DONE shards=%d..%d elapsed=%.1fmin Dfree=%.2fGiB" % (start, end - 1, (time.time() - t0) / 60, free_gib()))


SOURCE_FILES = sorted(glob.glob(os.path.join(SRC, "*.parquet")))

if __name__ == "__main__":
    main()