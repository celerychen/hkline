# 重压按票分片：修复 ts/amount 误开字典编码导致的体积膨胀。
# 流式逐行组读写（内存峰值=单行组），tmp 写好后原地替换；可断点续跑。
import os
import glob
import time
import ctypes
import pyarrow.parquet as pq

ROOT = r"D:\BaiduNetdiskDownload\1min_by_symbol"
DICT_COLS = ["symbol", "open", "high", "low", "close", "volume"]
MIN_FREE_GIB = 10.0
ROW_GROUP_SIZE = 200000


def log(msg):
    print(msg, flush=True)


def free_gib():
    free = ctypes.c_ulonglong(0)
    ctypes.windll.kernel32.GetDiskFreeSpaceExW(ROOT, None, None, ctypes.byref(free))
    return free.value / 2**30


def already_done(path):
    md = pq.ParquetFile(path).metadata
    if md.num_row_groups == 0:
        return False
    return "DELTA_BINARY_PACKED" in md.row_group(0).column(0).encodings


def main():
    files = sorted(glob.glob(os.path.join(ROOT, "shard_*.parquet")))
    t0 = time.time()
    before_tot = after_tot = 0
    for i, path in enumerate(files):
        before = os.path.getsize(path)
        before_tot += before
        if already_done(path):
            after_tot += before
            log("shard %03d skip (already recompressed)" % i)
            continue
        fg = free_gib()
        if fg < MIN_FREE_GIB:
            log("ABORT: D free %.2f GiB < %.2f GiB threshold" % (fg, MIN_FREE_GIB))
            return
        pf = pq.ParquetFile(path)
        nrows_src = pf.metadata.num_rows
        schema = pf.schema_arrow
        pf.close()   # Windows: 不关掉源句柄 os.replace 会拒绝访问
        tmp = path + ".tmp"
        t = time.time()
        reused = False
        if os.path.exists(tmp):
            try:
                tmd = pq.ParquetFile(tmp).metadata
                reused = (tmd.num_rows == nrows_src and tmd.num_row_groups > 0
                          and "DELTA_BINARY_PACKED" in tmd.row_group(0).column(0).encodings)
            except Exception:
                reused = False
            if not reused:
                os.remove(tmp)
        if not reused:
            w = pq.ParquetWriter(
                tmp, schema, compression="zstd", compression_level=12,
                use_dictionary=DICT_COLS, column_encoding={"ts": "DELTA_BINARY_PACKED"})
            rows = 0
            r = pq.ParquetFile(path)
            for rg in range(r.metadata.num_row_groups):
                tb = r.read_row_group(rg)
                rows += tb.num_rows
                w.write_table(tb, row_group_size=ROW_GROUP_SIZE)
            w.close()
            r.close()
            if rows != nrows_src:
                log("ABORT: shard %03d row count mismatch %d != %d" % (i, rows, nrows_src))
                os.remove(tmp)
                return
        after = os.path.getsize(tmp)
        os.replace(tmp, path)
        after_tot += after
        log("shard %03d rows=%d %.3f->%.3f GiB %.0fs%s Dfree=%.2fGiB"
            % (i, nrows_src, before / 2**30, after / 2**30, time.time() - t,
               " (reused tmp)" if reused else "", free_gib()))
    log("DONE shards=%d before=%.1fGiB after=%.1fGiB saved=%.1fGiB elapsed=%.1fmin Dfree=%.2fGiB"
        % (len(files), before_tot / 2**30, after_tot / 2**30,
           (before_tot - after_tot) / 2**30, (time.time() - t0) / 60, free_gib()))


if __name__ == "__main__":
    main()