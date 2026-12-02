# 从现有按票分片流式重组：剔除可转债（沪110/111/113/118，深123/127/128），
# 其余按原字符顺序重排为每 100 票一片。新产物先写 *_new 目录，验证后再替换。
import os
import sys
import json
import time
import ctypes
import pyarrow as pa
import pyarrow.parquet as pq
import pyarrow.compute as pc

OUT = r"D:\BaiduNetdiskDownload\1min_by_symbol"
NEW = r"D:\BaiduNetdiskDownload\1min_by_symbol.new"
SHARD_SIZE = 100
MIN_FREE_GIB = 10.0
ROW_GROUP_SIZE = 200000
DICT_COLS = ["symbol", "open", "high", "low", "close", "volume"]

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

CB_SH_PREFIX = ("110", "111", "113", "118")   # 沪市可转债
CB_SZ_PREFIX = ("123", "127", "128")          # 深市可转债


def log(msg):
    print(msg, flush=True)


def free_gib():
    free = ctypes.c_ulonglong(0)
    ctypes.windll.kernel32.GetDiskFreeSpaceExW(NEW, None, None, ctypes.byref(free))
    return free.value / 2**30


def is_cb(sym):
    code, _, mkt = sym.partition(".")
    if mkt == "XSHG":
        return code[:3] in CB_SH_PREFIX
    if mkt == "XSHE":
        return code[:3] in CB_SZ_PREFIX
    return False


def main():
    old_syms = json.load(open(os.path.join(OUT, "index.json"), encoding="utf-8"))["symbols"]
    new_syms = [s for s in old_syms if not is_cb(s)]
    dropped = len(old_syms) - len(new_syms)
    log("old=%d dropped_cb=%d new=%d" % (len(old_syms), dropped, len(new_syms)))
    old_shard = {s: i // SHARD_SIZE for i, s in enumerate(old_syms)}

    os.makedirs(NEW, exist_ok=True)
    with open(os.path.join(NEW, "index.txt"), "w", encoding="utf-8") as f:
        f.write("%d\n" % SHARD_SIZE)
        for s in new_syms:
            f.write(s + "\n")
    with open(os.path.join(NEW, "index.json"), "w", encoding="utf-8") as f:
        json.dump({"shard_size": SHARD_SIZE, "symbols": new_syms}, f, ensure_ascii=False)

    nshard = (len(new_syms) + SHARD_SIZE - 1) // SHARD_SIZE
    args = sys.argv[1:]
    start, end = 0, nshard
    if "--start" in args:
        start = int(args[args.index("--start") + 1])
    if "--end" in args:
        end = int(args[args.index("--end") + 1])

    t0 = time.time()
    for k in range(start, end):
        path = os.path.join(NEW, "shard_%03d.parquet" % k)
        if os.path.exists(path):
            log("shard %03d skip (exists)" % k)
            continue
        if free_gib() < MIN_FREE_GIB:
            log("ABORT: D free %.2f GiB < %.2f GiB threshold" % (free_gib(), MIN_FREE_GIB))
            sys.exit(1)
        targets = new_syms[k * SHARD_SIZE:(k + 1) * SHARD_SIZE]
        vec = pa.array(targets)
        need = sorted({old_shard[s] for s in targets})
        tmp = path + ".tmp"
        w = pq.ParquetWriter(tmp, OUT_SCHEMA, compression="zstd", compression_level=12,
                             use_dictionary=DICT_COLS,
                             column_encoding={"ts": "DELTA_BINARY_PACKED"})
        lo_sym, hi_sym = targets[0], targets[-1]
        rows = 0
        for osh in need:
            src = os.path.join(OUT, "shard_%03d.parquet" % osh)
            pf = pq.ParquetFile(src)
            for rg in range(pf.metadata.num_row_groups):
                try:
                    st = pf.metadata.row_group(rg).column(1).statistics
                except Exception:
                    st = None
                if st is not None and st.has_min_max:
                    if st.max < lo_sym or st.min > hi_sym:
                        continue
                tb = pf.read_row_group(rg)
                sy = tb["symbol"]
                if pa.types.is_dictionary(sy.type):
                    sy = sy.cast(pa.string())
                t2 = tb.filter(pc.is_in(sy, value_set=vec))
                if t2.num_rows == 0:
                    continue
                t2 = t2.select(OUT_SCHEMA.names).cast(OUT_SCHEMA)
                w.write_table(t2, row_group_size=ROW_GROUP_SIZE)
                rows += t2.num_rows
            pf.close()
        w.close()
        os.replace(tmp, path)
        log("shard %03d [%s..%s] rows=%d old_shards=%s Dfree=%.2fGiB"
            % (k, targets[0], targets[-1], rows, need, free_gib()))
    log("DONE shards=%d..%d elapsed=%.1fmin Dfree=%.2fGiB"
        % (start, end - 1, (time.time() - t0) / 60, free_gib()))


if __name__ == "__main__":
    main()