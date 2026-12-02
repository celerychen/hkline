# 拆分 >400MiB 的分片：每片按前/后 50 只拆成两个文件；其余片硬链接不动。
# 新目录 *_new + 索引 v2（显式 symbol->片号），验证后替换。
import os
import sys
import glob
import json
import time
import ctypes
import pyarrow as pa
import pyarrow.parquet as pq
import pyarrow.compute as pc

OUT = r"D:\BaiduNetdiskDownload\1min_by_symbol"
NEW = r"D:\BaiduNetdiskDownload\1min_by_symbol.new"
LIMIT = 400 * 2**20
SPLIT = 50
ROW_GROUP_SIZE = 200000
MIN_FREE_GIB = 10.0
DICT_COLS = ["symbol", "open", "high", "low", "close", "volume"]


def log(msg):
    print(msg, flush=True)


def free_gib():
    free = ctypes.c_ulonglong(0)
    ctypes.windll.kernel32.GetDiskFreeSpaceExW(NEW, None, None, ctypes.byref(free))
    return free.value / 2**30


def mk_writer(path, schema):
    return pq.ParquetWriter(path, schema, compression="zstd", compression_level=12,
                            use_dictionary=DICT_COLS,
                            column_encoding={"ts": "DELTA_BINARY_PACKED"})


def split_pair(src, dst_a, dst_b, targets_a, targets_b):
    pf = pq.ParquetFile(src)
    sch = pf.schema_arrow
    va = pa.array(targets_a)
    tmp_a, tmp_b = dst_a + ".tmp", dst_b + ".tmp"
    wa, wb = mk_writer(tmp_a, sch), mk_writer(tmp_b, sch)
    na = nb = 0
    for rg in range(pf.metadata.num_row_groups):
        tb = pf.read_row_group(rg)
        sy = tb.column("symbol")
        if pa.types.is_dictionary(sy.type):
            sy = sy.cast(pa.string())
        mask = pc.is_in(sy, value_set=va)
        ta = tb.filter(mask)
        tbb = tb.filter(pc.invert(mask))
        if ta.num_rows:
            wa.write_table(ta, row_group_size=ROW_GROUP_SIZE)
            na += ta.num_rows
        if tbb.num_rows:
            wb.write_table(tbb, row_group_size=ROW_GROUP_SIZE)
            nb += tbb.num_rows
    wa.close()
    wb.close()
    nrows = pf.metadata.num_rows
    pf.close()
    os.replace(tmp_a, dst_a)
    os.replace(tmp_b, dst_b)
    return na, nb, nrows


def main():
    syms = json.load(open(os.path.join(OUT, "index.json"), encoding="utf-8"))["symbols"]
    files = sorted(glob.glob(os.path.join(OUT, "shard_*.parquet")))
    os.makedirs(NEW, exist_ok=True)

    plan = {}            # 旧片号 k -> [新片号...]（超限片两个，其余一个）
    nid = 0
    for src in files:
        k = int(os.path.basename(src)[6:9])
        if os.path.getsize(src) <= LIMIT:
            plan[k] = [nid]
            nid += 1
        else:
            plan[k] = [nid, nid + 1]
            nid += 2
    nfiles_total = nid

    args = sys.argv[1:]
    start = int(args[args.index("--start") + 1]) if "--start" in args else 0
    end = int(args[args.index("--end") + 1]) if "--end" in args else len(files)

    t0 = time.time()
    for fi in range(start, end):
        src = files[fi]
        k = int(os.path.basename(src)[6:9])
        targets = syms[k * 100:(k + 1) * 100]
        ids = plan[k]
        sz = os.path.getsize(src)
        if len(ids) == 1:
            dst = os.path.join(NEW, "shard_%03d.parquet" % ids[0])
            if not os.path.exists(dst):
                os.link(src, dst)
            log("shard %03d -> %03d keep  %.0fMiB" % (k, ids[0], sz / 2**20))
            continue
        if free_gib() < MIN_FREE_GIB:
            log("ABORT: D free %.2f GiB < %.2f GiB threshold" % (free_gib(), MIN_FREE_GIB))
            sys.exit(1)
        dst_a = os.path.join(NEW, "shard_%03d.parquet" % ids[0])
        dst_b = os.path.join(NEW, "shard_%03d.parquet" % ids[1])
        t = time.time()
        if os.path.exists(dst_a) and os.path.exists(dst_b):
            na = pq.ParquetFile(dst_a).metadata.num_rows
            nb = pq.ParquetFile(dst_b).metadata.num_rows
            nrows = pq.ParquetFile(src).metadata.num_rows
        else:
            na, nb, nrows = split_pair(src, dst_a, dst_b, targets[:SPLIT], targets[SPLIT:])
        if na + nb != nrows:
            log("ABORT: shard %03d rows mismatch %d+%d != %d" % (k, na, nb, nrows))
            sys.exit(1)
        log("shard %03d -> %03d+%03d split %.0fMiB -> %.0f+%.0fMiB rows=%d %d+%d %.0fs Dfree=%.2fGiB"
            % (k, ids[0], ids[1], sz / 2**20,
               os.path.getsize(dst_a) / 2**20, os.path.getsize(dst_b) / 2**20,
               nrows, na, nb, time.time() - t, free_gib()))

    if end < len(files):
        log("PARTIAL %d..%d done, elapsed=%.1fmin" % (start, end - 1, (time.time() - t0) / 60))
        return

    shard_of = [0] * len(syms)
    for k in sorted(plan):
        ids = plan[k]
        for j, s in enumerate(syms[k * 100:(k + 1) * 100]):
            shard_of[k * 100 + j] = ids[0] if len(ids) == 1 or j < SPLIT else ids[1]
    with open(os.path.join(NEW, "index.txt"), "w", encoding="utf-8") as f:
        f.write("v2 %d\n" % nfiles_total)
        for i, s in enumerate(syms):
            f.write("%s\t%d\n" % (s, shard_of[i]))
    with open(os.path.join(NEW, "index.json"), "w", encoding="utf-8") as f:
        json.dump({"format": "v2", "limit_bytes": LIMIT, "symbols": syms,
                   "shard_of": shard_of}, f, ensure_ascii=False)
    log("DONE files=%d elapsed=%.1fmin Dfree=%.2fGiB" % (nfiles_total, (time.time() - t0) / 60, free_gib()))


if __name__ == "__main__":
    main()