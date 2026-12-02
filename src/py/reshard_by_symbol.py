# -*- coding: utf-8 -*-
"""按票重排 1min 归档：sh+sz 全品种每 100 只一个分片，分片内按 (symbol, ts) 排序。

输出 D:/BaiduNetdiskDownload/1min_by_symbol/shard_NNN.parquet + index.json。
原归档 D:/BaiduNetdiskDownload/1min 始终保留不动。

逐分片提取（磁盘安全：磁盘上只有最终有序分片，无中间膨胀）：
  对每个分片，扫描原归档全部文件，按 symbol 行组统计裁剪 + pc.is_in 精确过滤
  出该组股票的全部历史，concat 后 sort_by(symbol, ts)，zstd 写最终分片。
可断点续跑（跳过已存在分片），每片前检查 D 盘剩余空间，低于阈值中止。

用法:
  python reshard_by_symbol.py --only 0      # 试跑第 0 片测速
  python reshard_by_symbol.py               # 全量 95 片
  python reshard_by_symbol.py --force        # 重做已存在分片
"""
import argparse
import gc
import glob
import json
import os
import shutil
import sys
import time

import pyarrow as pa
import pyarrow.compute as pc
import pyarrow.parquet as pq

SRC = "D:/BaiduNetdiskDownload/1min"
OUT = "D:/BaiduNetdiskDownload/1min_by_symbol"
SYMBOLS_JSON = "C:/new_tdx64_reversed/tools/data/all_symbols.json"
SHARD_SIZE = 100
MIN_FREE_GIB = 15.0
ROW_GROUP_SIZE = 200000
# kline 只需 8 列；source/ingested_at 溯源保留在原归档，新布局精简以控体积/内存
COLS = ["ts", "symbol", "open", "high", "low", "close", "volume", "amount"]


def log(msg):
    print(msg, flush=True)


def free_gib():
    return shutil.disk_usage("D:/").free / 1024 ** 3


def build_index():
    syms = json.load(open(SYMBOLS_JSON))
    syms = sorted(s for s in syms if s.endswith((".XSHG", ".XSHE")))
    num_shards = (len(syms) + SHARD_SIZE - 1) // SHARD_SIZE
    os.makedirs(OUT, exist_ok=True)
    idx = {"shard_size": SHARD_SIZE, "num_shards": num_shards,
           "count": len(syms), "symbols": syms}
    with open(os.path.join(OUT, "index.json"), "w") as f:
        json.dump(idx, f)
    return syms, num_shards


def extract_shard(shard, syms, src_files):
    target = syms[shard * SHARD_SIZE:(shard + 1) * SHARD_SIZE]
    lo, hi = target[0], target[-1]
    value_set = pa.array(target, type=pa.string())
    tables = []
    scanned_rg = 0
    kept_rg = 0
    for p in src_files:
        pf = pq.ParquetFile(p)
        md = pf.metadata
        sym_idx = pf.schema_arrow.get_field_index("symbol")
        for rg in range(md.num_row_groups):
            scanned_rg += 1
            st = md.row_group(rg).column(sym_idx).statistics
            if st is not None and st.has_min_max:
                if hi < st.min or lo > st.max:
                    continue
            kept_rg += 1
            tbl = pf.read_row_group(rg, columns=COLS)
            mask = pc.is_in(tbl["symbol"], value_set=value_set)
            sub = tbl.filter(mask)
            if sub.num_rows > 0:
                tables.append(sub)
    if not tables:
        return 0, scanned_rg, kept_rg
    full = pa.concat_tables(tables)
    del tables
    gc.collect()
    # pandas category 排序：symbol 用分类码(int8)而非对象字符串，内存高效、无磁盘溢写
    pdf = full.to_pandas(categories=["symbol"])
    del full
    gc.collect()
    pdf["symbol"] = pdf["symbol"].cat.set_categories(target)  # target 已升序 -> 排序即字典序
    pdf.sort_values(["symbol", "ts"], inplace=True, kind="mergesort")
    out = pa.Table.from_pandas(pdf, preserve_index=False)
    del pdf
    gc.collect()
    out_path = os.path.join(OUT, "shard_%03d.parquet" % shard)
    tmp = out_path + ".tmp"
    pq.write_table(out, tmp, compression="zstd", compression_level=12,
                   row_group_size=ROW_GROUP_SIZE)
    os.replace(tmp, out_path)
    n = out.num_rows
    del out
    gc.collect()
    return n, scanned_rg, kept_rg


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", type=int, default=None, help="只做指定分片")
    ap.add_argument("--start", type=int, default=0)
    ap.add_argument("--end", type=int, default=None)
    ap.add_argument("--force", action="store_true", help="重做已存在分片")
    args = ap.parse_args()

    syms, num_shards = build_index()
    src_files = sorted(glob.glob(SRC + "/*.parquet"))
    log("symbols=%d num_shards=%d shard_size=%d src_files=%d"
        % (len(syms), num_shards, SHARD_SIZE, len(src_files)))
    log("OUT=%s  D free=%.2f GiB" % (OUT, free_gib()))

    if args.only is not None:
        shards = [args.only]
    else:
        shards = list(range(args.start, args.end if args.end is not None else num_shards))

    t_all = time.time()
    done_rows = 0
    for shard in shards:
        out_path = os.path.join(OUT, "shard_%03d.parquet" % shard)
        if os.path.exists(out_path) and not args.force:
            log("shard %03d skip (exists)" % shard)
            continue
        fg = free_gib()
        if fg < MIN_FREE_GIB:
            log("ABORT: D free %.2f GiB < %.2f GiB threshold" % (fg, MIN_FREE_GIB))
            sys.exit(2)
        target = syms[shard * SHARD_SIZE:(shard + 1) * SHARD_SIZE]
        t = time.time()
        n, scanned_rg, kept_rg = extract_shard(shard, syms, src_files)
        dt = time.time() - t
        done_rows += n
        log("shard %03d [%s..%s] rows=%d rg=%d/%d %.1fs  Dfree=%.2fGiB"
            % (shard, target[0], target[-1], n, kept_rg, scanned_rg, dt, free_gib()))
    log("DONE shards=%d rows=%d elapsed=%.1fmin Dfree=%.2fGiB"
        % (len(shards), done_rows, (time.time() - t_all) / 60, free_gib()))


if __name__ == "__main__":
    main()