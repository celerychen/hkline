# 再切：把超过体积阈值的分片按符号数对半拆（100→2×50、50→2×25、14→2×7），
# 重建索引 v2（symbol→片号）并更新 state.json；目录级替换，行数校验不变性。
#
#   python rebalance_shards.py [--archive DIR] [--limit-mb 400] [--workers N] [--keep-old] [--dry-run]
#
# 无损：拆前后总行数逐文件核对一致；未拆文件用 NTFS 硬链接复用（零额外磁盘）。
# 说明：--limit-mb 仅用于测试；生产保持 400。
import os
import sys
import glob
import json
import time
import shutil
import argparse
from concurrent.futures import ProcessPoolExecutor

import numpy as np
import pyarrow as pa
import pyarrow.parquet as pq
import pyarrow.compute as pc

ARCHIVE = r"D:\BaiduNetdiskDownload\1min_by_symbol"
DICT_COLS = ["symbol", "open", "high", "low", "close", "volume"]
ROW_GROUP_SIZE = 200000
STATE_NAME = "state.json"


def log(msg):
    print(msg, flush=True)


def split_file(src, dst_a, dst_b, syms):
    """按符号列表对半拆：前 n/2 只进 dst_a，其余进 dst_b（保持各自顺序）。无损。"""
    n = len(syms) // 2
    part_a = set(syms[:n])
    pf = pq.ParquetFile(src)
    sch = pf.schema_arrow
    va = pa.array(syms[:n])
    wa = pq.ParquetWriter(dst_a + ".tmp", sch, compression="zstd", compression_level=12,
                          use_dictionary=DICT_COLS, column_encoding={"ts": "DELTA_BINARY_PACKED"})
    wb = pq.ParquetWriter(dst_b + ".tmp", sch, compression="zstd", compression_level=12,
                          use_dictionary=DICT_COLS, column_encoding={"ts": "DELTA_BINARY_PACKED"})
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
    total = pf.metadata.num_rows
    pf.close()
    if na + nb != total:
        raise RuntimeError("split rows mismatch %d+%d != %d (%s)" % (na, nb, total, src))
    os.replace(dst_a + ".tmp", dst_a)
    os.replace(dst_b + ".tmp", dst_b)
    return na, nb


def plan_split(index, archive, limit_bytes):
    """返回 (plan, present_ids)。plan[old_id] = [(new_id, symbols), ...]"""
    symbols = index["symbols"]
    shard_of = index["shard_of"]
    file_syms = {}
    for i, s in enumerate(symbols):
        file_syms.setdefault(shard_of[i], []).append(s)
    present = sorted(file_syms.keys())
    plan = {}
    nid = 0
    for oid in present:
        syms = file_syms[oid]
        path = os.path.join(archive, "shard_%03d.parquet" % oid)
        size = os.path.getsize(path) if os.path.exists(path) else 0
        if size > limit_bytes and len(syms) > 1:
            n = len(syms) // 2
            plan[oid] = [(nid, syms[:n]), (nid + 1, syms[n:])]
            nid += 2
        else:
            plan[oid] = [(nid, syms)]
            nid += 1
    return plan, present, nid


def do_split_job(item):
    """进程池任务：拆分单个文件（参数与返回值均可 pickle）"""
    oid, src, dst_a, dst_b, syms = item
    na, nb = split_file(src, dst_a, dst_b, syms)
    return {"oid": oid, "a": os.path.basename(dst_a), "b": os.path.basename(dst_b),
            "na": na, "nb": nb, "sa": os.path.getsize(dst_a), "sb": os.path.getsize(dst_b)}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--archive", default=ARCHIVE)
    ap.add_argument("--limit-mb", type=float, default=400.0)
    ap.add_argument("--workers", type=int, default=4)
    ap.add_argument("--keep-old", action="store_true", help="替换后保留旧目录（默认删除）")
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    limit = int(args.limit_mb * 2**20)
    arch = args.archive
    idx_path = os.path.join(arch, "index.json")
    index = json.load(open(idx_path, encoding="utf-8"))
    symbols, shard_of = index["symbols"], index["shard_of"]

    plan, present, nfiles = plan_split(index, arch, limit)
    to_split = [oid for oid in present if len(plan[oid]) == 2]
    log("files=%d (present ids=%d)  to_split=%d  -> %d files after"
        % (len(glob.glob(os.path.join(arch, "shard_*.parquet"))), len(present), len(to_split), nfiles))
    if not to_split:
        log("nothing to split (all files <= %.0f MiB)" % args.limit_mb)
        return

    # 行数基线（拆前后必须一致）
    old_total = 0
    for oid in present:
        old_total += pq.ParquetFile(os.path.join(arch, "shard_%03d.parquet" % oid)).metadata.num_rows

    reb = arch.rstrip("\\/") + ".rebal"
    if os.path.exists(reb) and not args.dry_run:
        log("ABORT: %s already exists (leftover? remove it first)" % reb)
        sys.exit(1)
    if args.dry_run:
        for oid in to_split:
            path = os.path.join(arch, "shard_%03d.parquet" % oid)
            log("  would split shard %03d (%.0f MiB, %d syms) -> %03d + %03d"
                % (oid, os.path.getsize(path) / 2**20, len(plan[oid][0][1]) + len(plan[oid][1][1]),
                   plan[oid][0][0], plan[oid][1][0]))
        log("dry-run: no changes")
        return

    os.makedirs(reb, exist_ok=True)
    t0 = time.time()

    # 1) 未拆：硬链接；拆：写两份
    jobs = []
    for oid in present:
        src = os.path.join(arch, "shard_%03d.parquet" % oid)
        parts = plan[oid]
        if len(parts) == 1:
            dst = os.path.join(reb, "shard_%03d.parquet" % parts[0][0])
            if not os.path.exists(dst):
                os.link(src, dst)
        else:
            dst_a = os.path.join(reb, "shard_%03d.parquet" % parts[0][0])
            dst_b = os.path.join(reb, "shard_%03d.parquet" % parts[1][0])
            jobs.append((oid, src, dst_a, dst_b, parts[0][1] + parts[1][1]))

    if args.workers > 1 and len(jobs) > 1:
        with ProcessPoolExecutor(max_workers=args.workers) as ex:
            results = list(ex.map(do_split_job, jobs))
    else:
        results = [do_split_job(it) for it in jobs]
    for r in results:
        log("split shard %03d -> %s(%.0fMiB)+%s(%.0fMiB) rows=%d+%d"
            % (r["oid"], r["a"], r["sa"] / 2**20, r["b"], r["sb"] / 2**20, r["na"], r["nb"]))

    # 2) 校验总行数
    new_total = sum(pq.ParquetFile(f).metadata.num_rows
                    for f in glob.glob(os.path.join(reb, "shard_*.parquet")))
    if new_total != old_total:
        log("ABORT: total rows changed %d -> %d" % (old_total, new_total))
        sys.exit(1)
    log("rows check OK: %d" % new_total)

    # 3) 索引 + state
    new_shard_of = [0] * len(symbols)
    rank = {s: i for i, s in enumerate(symbols)}
    for oid in present:
        for nid, syms in plan[oid]:
            for s in syms:
                new_shard_of[rank[s]] = nid
    with open(os.path.join(reb, "index.txt"), "w", encoding="utf-8") as f:
        f.write("v2 %d\n" % nfiles)
        for i, s in enumerate(symbols):
            f.write("%s\t%d\n" % (s, new_shard_of[i]))
    index_new = dict(index)
    index_new["format"] = "v2"
    index_new["shard_of"] = new_shard_of
    json.dump(index_new, open(os.path.join(reb, "index.json"), "w", encoding="utf-8"),
              ensure_ascii=False)
    state_path = os.path.join(arch, STATE_NAME)
    if os.path.exists(state_path):
        state = json.load(open(state_path, encoding="utf-8"))
        state["files"] = nfiles
        state["updated_at"] = time.strftime("%Y-%m-%dT%H:%M:%S%z")
        json.dump(state, open(os.path.join(reb, STATE_NAME), "w", encoding="utf-8"),
                  ensure_ascii=False)

    # 4) 目录替换
    prev = arch.rstrip("\\/") + ".prev"
    if os.path.exists(prev):
        log("ABORT: %s exists (remove first)" % prev)
        sys.exit(1)
    os.rename(arch, prev)
    os.rename(reb, arch)
    log("swapped: %s -> %s (elapsed %.0fs)" % (prev, arch, time.time() - t0))
    if args.keep_old:
        log("old archive kept at %s" % prev)
    else:
        shutil.rmtree(prev, ignore_errors=True)
        log("old archive removed")


if __name__ == "__main__":
    main()