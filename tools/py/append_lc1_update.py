# 归档状态清单 + 通达信 lc1 增量追加。
#
#   python append_lc1_update.py --init                 # 生成/刷新 state.json（covered_until 等）
#   python append_lc1_update.py [--dry-run] [--workers N]
#
# 追加：逐票解析 lc1，取「晚于该票在归档中最后一根」的 bar（幂等，可中断重跑），
# 按 (symbol, ts) 规范顺序合并回分片（流式重写 + tmp 原子替换 + 行数校验）。
# 09:30 若出现（241 口径）折进 09:31；tdx lc1 本身 240 则 no-op。
import os
import sys
import glob
import json
import time
import argparse
from datetime import datetime, timezone, timedelta

import numpy as np
import pandas as pd
import pyarrow as pa
import pyarrow.parquet as pq

ARCHIVE = r"D:\BaiduNetdiskDownload\1min_by_symbol"
VIPDOC = r"C:\new_tdx64\vipdoc"
STATE_NAME = "state.json"
DICT_COLS = ["symbol", "open", "high", "low", "close", "volume"]
ROW_GROUP_SIZE = 200000
BJ = timezone(timedelta(hours=8))
BJ_OFFSET_MS = 8 * 3600 * 1000

LC1_DTYPE = np.dtype([
    ("date", "<u2"), ("minute", "<u2"),
    ("open", "<f4"), ("high", "<f4"), ("low", "<f4"), ("close", "<f4"),
    ("amount", "<f4"), ("volume", "<u4"), ("reserved", "<u4"),
])


def log(msg):
    print(msg, flush=True)


# ---------------- state.json ----------------

def scan_archive(archive):
    """全量扫描：总行数、全局最大 ts、每票在归档中的最后一根 ts（精确）。"""
    files = sorted(glob.glob(os.path.join(archive, "shard_*.parquet")))
    rows = 0
    max_ts = 0
    last_ts = {}
    for f in files:
        pf = pq.ParquetFile(f)
        md = pf.metadata
        rows += md.num_rows
        for rg in range(md.num_row_groups):
            tb = pf.read_row_group(rg, columns=["ts", "symbol"])
            d = tb.column("symbol").combine_chunks()
            if not pa.types.is_dictionary(d.type):
                d = d.dictionary_encode()
            idx = d.indices.to_numpy(zero_copy_only=False)
            dic = d.dictionary.to_pylist()
            ts = tb.column("ts").combine_chunks().to_numpy(zero_copy_only=False)
            if len(idx) == 0:
                continue
            change = np.nonzero(idx[1:] != idx[:-1])[0] + 1
            starts = np.concatenate(([0], change))
            ends = np.concatenate((change, [len(idx)]))
            for a, b in zip(starts, ends):
                sym = dic[idx[a]]
                t = int(ts[b - 1])
                if t > last_ts.get(sym, 0):
                    last_ts[sym] = t
            max_ts = max(max_ts, int(ts[-1]))
        pf.close()
    iso = datetime.fromtimestamp(max_ts / 1000, BJ).strftime("%Y-%m-%d") if max_ts else ""
    return {"files": len(files), "rows": rows, "max_ts": max_ts,
            "covered_until": int(iso.replace("-", "")) if iso else 0,
            "covered_until_iso": iso, "last_ts": last_ts}


def write_state(archive):
    info = scan_archive(archive)
    idx_path = os.path.join(archive, "index.json")
    symbols = 0
    if os.path.exists(idx_path):
        symbols = len(json.load(open(idx_path, encoding="utf-8"))["symbols"])
    state = {
        "version": 2,
        "covered_until": info["covered_until"],
        "covered_until_iso": info["covered_until_iso"],
        "files": info["files"],
        "symbols": symbols,
        "rows": info["rows"],
        "last_ts": {s: int(t) for s, t in info["last_ts"].items()},
        "updated_at": datetime.now(BJ).isoformat(timespec="seconds"),
    }
    with open(os.path.join(archive, STATE_NAME), "w", encoding="utf-8") as f:
        json.dump(state, f, ensure_ascii=False)
    return state


# ---------------- lc1 解析 ----------------

def lc1_to_arrays(path):
    """返回 dict: ts(epoch ms int64), open/high/low/close/volume/amount（numpy）"""
    try:
        buf = np.fromfile(path, dtype=LC1_DTYPE)
    except ValueError:
        return None
    if buf.size == 0:
        return None
    d = buf["date"].astype(np.int64)
    y = d // 2048 + 2004
    m = d % 2048 // 100
    day = d % 2048 % 100
    mi = buf["minute"].astype(np.int64)
    hh = mi // 60
    mm = mi % 60
    ts = pd.to_datetime({"year": y, "month": m, "day": day, "hour": hh, "minute": mm})
    ts_ms = ts.astype("int64").to_numpy() // 10**6 - BJ_OFFSET_MS   # 北京墙钟 → epoch ms
    return {
        "ts": ts_ms,
        "open": buf["open"].astype(np.float64),
        "high": buf["high"].astype(np.float64),
        "low": buf["low"].astype(np.float64),
        "close": buf["close"].astype(np.float64),
        "volume": buf["volume"].astype(np.float64),
        "amount": buf["amount"].astype(np.float64),
    }


def fold_0930(arr):
    """09:30 折进 09:31（若有 241 口径）；返回按 ts 升序的新数组组"""
    ts = arr["ts"]
    order = np.argsort(ts, kind="stable")
    if not np.array_equal(order, np.arange(len(ts))):
        arr = {k: v[order] for k, v in arr.items()}
        ts = arr["ts"]
    if len(ts) < 2:
        return arr
    mod = ((ts // 60000) + 480) % 1440
    paired = np.zeros(len(ts), dtype=bool)
    paired[:-1] = (mod[:-1] == 570) & (mod[1:] == 571)
    if not paired.any():
        return arr
    src = np.nonzero(paired)[0]
    dst = src + 1
    a = {k: v.copy() for k, v in arr.items()}
    a["open"][dst] = a["open"][src]
    a["high"][dst] = np.maximum(a["high"][src], a["high"][dst])
    a["low"][dst] = np.minimum(a["low"][src], a["low"][dst])
    a["volume"][dst] += a["volume"][src]
    a["amount"][dst] += a["amount"][src]
    keep = ~paired
    return {k: v[keep] for k, v in a.items()}


def last_record_ts(path):
    """lc1 末条记录的 epoch ms（用于快速跳过未更新的文件）"""
    try:
        size = os.path.getsize(path)
        if size < 32 or size % 32 != 0:
            return 0
        with open(path, "rb") as f:
            f.seek(size - 32)
            rec = np.frombuffer(f.read(32), dtype=LC1_DTYPE)[0]
        d = int(rec["date"])
        y, m, day = d // 2048 + 2004, d % 2048 // 100, d % 2048 % 100
        mi = int(rec["minute"])
        ts = pd.to_datetime({"year": [y], "month": [m], "day": [day],
                             "hour": [mi // 60], "minute": [mi % 60]})
        return int(ts.astype("int64")[0]) // 10**6 - BJ_OFFSET_MS
    except Exception:
        return 0


def collect_new_bars(vipdoc, symbols, last_ts):
    """返回 ({sym: arrays}, missing_count)。
    只含 ts 严格大于该票在归档中最后一根的 bar（重叠区用归档版本，绝不重复写入）。"""
    out = {}
    missing = 0
    for sym in symbols:
        mkt = "sh" if sym.endswith("XSHG") else "sz"
        code = mkt + sym.split(".")[0]
        path = os.path.join(vipdoc, mkt, "minline", code + ".lc1")
        if not os.path.exists(path):
            missing += 1
            continue
        last = int(last_ts.get(sym, 0))
        if last_record_ts(path) <= last:   # 快速跳过：lc1 末根不晚于归档末根
            continue
        arr = lc1_to_arrays(path)
        if arr is None:
            continue
        arr = fold_0930(arr)
        mask = arr["ts"] > last
        if not mask.any():
            continue
        out[sym] = {k: v[mask] for k, v in arr.items()}
    return out, missing


# ---------------- 合并单文件（进程池 worker） ----------------

def merge_file(archive, file_idx, new_bars, dry_run, vipdoc=None, prefer_lc1=False, last_ref=None):
    path = os.path.join(archive, "shard_%03d.parquet" % file_idx)
    before = os.path.getsize(path)
    pf = pq.ParquetFile(path)
    old_rows = pf.metadata.num_rows
    sch = pf.schema_arrow
    tmp = path + ".tmp"
    writer = pq.ParquetWriter(tmp, sch, compression="zstd", compression_level=12,
                              use_dictionary=DICT_COLS,
                              column_encoding={"ts": "DELTA_BINARY_PACKED"})
    pending = dict(new_bars)
    appended = 0
    replaced = 0
    last_ts = {}
    cur = [None]
    overlap_cache = {}
    lc1_cache = {}
    prep_done = set()

    def get_lc1(sym):
        if sym in lc1_cache:
            return lc1_cache[sym]
        arr = None
        if vipdoc:
            mkt = "sh" if sym.endswith("XSHG") else "sz"
            p = os.path.join(vipdoc, mkt, "minline", mkt + sym.split(".")[0] + ".lc1")
            if os.path.exists(p):
                a = lc1_to_arrays(p)
                if a is not None:
                    arr = fold_0930(a)
        lc1_cache[sym] = arr
        return arr

    def get_overlap(sym):
        """lc1 在归档已覆盖区间（ts <= 归档末根）的值，用于"通达信为准"的逐根覆盖"""
        if not prefer_lc1 or last_ref is None:
            return None
        if sym in overlap_cache:
            return overlap_cache[sym]
        ent = None
        arr = get_lc1(sym)
        last = int(last_ref.get(sym, 0))
        if arr is not None and last > 0:
            m = arr["ts"] <= last
            if m.any():
                d = {int(t): (float(o), float(h), float(l), float(c), float(v), float(a))
                     for t, o, h, l, c, v, a in zip(
                         arr["ts"][m], arr["open"][m], arr["high"][m],
                         arr["low"][m], arr["close"][m], arr["volume"][m], arr["amount"][m])}
                ent = (arr["ts"][m], d)
        overlap_cache[sym] = ent
        return ent

    def flush(sym):
        nonlocal appended
        if sym is None or sym not in pending:
            return
        arr = pending.pop(sym)
        lt = last_ts.get(sym, -1)
        sel = arr["ts"] > lt
        n = int(sel.sum())
        if n == 0:
            return
        tb = pa.table({
            "ts": pa.array(arr["ts"][sel]),
            "symbol": pa.array(np.full(n, sym, dtype=object), type=pa.string()),
            "open": pa.array(arr["open"][sel]),
            "high": pa.array(arr["high"][sel]),
            "low": pa.array(arr["low"][sel]),
            "close": pa.array(arr["close"][sel]),
            "volume": pa.array(arr["volume"][sel]),
            "amount": pa.array(arr["amount"][sel]),
        }, schema=sch)
        writer.write_table(tb, row_group_size=ROW_GROUP_SIZE)
        appended += n
        last_ts[sym] = max(lt, int(arr["ts"][sel][-1]))

    for rg in range(pf.metadata.num_row_groups):
        tb = pf.read_row_group(rg)
        d = tb.column("symbol").combine_chunks()
        if not pa.types.is_dictionary(d.type):
            d = d.dictionary_encode()
        idx = d.indices.to_numpy(zero_copy_only=False)
        dic = d.dictionary.to_pylist()
        ts_np = tb.column("ts").combine_chunks().to_numpy(zero_copy_only=False)
        change = np.nonzero(idx[1:] != idx[:-1])[0] + 1
        starts = np.concatenate(([0], change))
        ends = np.concatenate((change, [len(idx)]))
        for a, b in zip(starts, ends):
            sym = dic[idx[a]]
            if sym != cur[0]:
                flush(cur[0])
                cur[0] = sym
                # 前置补齐：lc1 中早于该票归档首根的行，插在该票首段之前（只做一次）
                if sym in new_bars and sym not in prep_done:
                    prep_done.add(sym)
                    arr = get_lc1(sym)
                    if arr is not None:
                        first = int(ts_np[a])
                        m = arr["ts"] < first
                        n = int(m.sum())
                        if n:
                            tb_pre = pa.table({
                                "ts": pa.array(arr["ts"][m]),
                                "symbol": pa.array(np.full(n, sym, dtype=object), type=pa.string()),
                                "open": pa.array(arr["open"][m]),
                                "high": pa.array(arr["high"][m]),
                                "low": pa.array(arr["low"][m]),
                                "close": pa.array(arr["close"][m]),
                                "volume": pa.array(arr["volume"][m]),
                                "amount": pa.array(arr["amount"][m]),
                            }, schema=sch)
                            writer.write_table(tb_pre, row_group_size=ROW_GROUP_SIZE)
                            appended += n
            seg = tb.slice(int(a), int(b - a))
            if sym in new_bars:
                ent = get_overlap(sym)
                if ent is not None:
                    keys, d = ent
                    tsv = seg.column("ts").combine_chunks().to_numpy(zero_copy_only=False)
                    if len(tsv) and tsv.max() >= keys[0]:
                        m = np.isin(tsv, keys)
                        if m.any():
                            cols = {c: seg.column(c).combine_chunks()
                                    .to_numpy(zero_copy_only=False).copy()
                                    for c in ["open", "high", "low", "close", "volume", "amount"]}
                            for r in np.nonzero(m)[0]:
                                o, h, l, c, v, amt = d[int(tsv[r])]
                                # 只在"实际差异"时覆盖（忽略 float32 精度噪声 ~1e-7）
                                if (abs(cols["open"][r] - o) > 5e-4 or abs(cols["high"][r] - h) > 5e-4
                                        or abs(cols["low"][r] - l) > 5e-4 or abs(cols["close"][r] - c) > 5e-4
                                        or abs(cols["volume"][r] - v) > 0.5 or abs(cols["amount"][r] - amt) > 1.0):
                                    replaced += 1
                                    cols["open"][r], cols["high"][r] = o, h
                                    cols["low"][r], cols["close"][r] = l, c
                                    cols["volume"][r], cols["amount"][r] = v, amt
                            for name in cols:
                                seg = seg.set_column(sch.get_field_index(name), sch.field(name),
                                                     pa.array(cols[name]))
            writer.write_table(seg, row_group_size=ROW_GROUP_SIZE)
            last_ts[sym] = int(ts_np[b - 1])
    flush(cur[0])
    leftover = 0
    for sym in list(pending.keys()):
        n0 = appended
        flush(sym)
        leftover += appended - n0
    writer.close()
    pf.close()
    after = os.path.getsize(tmp)
    if dry_run:
        os.remove(tmp)
    else:
        os.replace(tmp, path)
    return {"file": file_idx, "old": old_rows, "appended": appended,
            "replaced": replaced,
            "size_before": before, "size_after": after, "leftover": leftover,
            "last_ts": {s: int(t) for s, t in last_ts.items()}}


def save_state(archive, state):
    with open(os.path.join(archive, STATE_NAME), "w", encoding="utf-8") as f:
        json.dump(state, f, ensure_ascii=False)


def purge_covered_lc1(vipdoc, symbols, last_ts, dry_run):
    """删除内容已被归档完全覆盖的 lc1（仅索引内 sh/sz 票；未覆盖/被占用则保留）。
    返回 (removed, kept, freed_bytes)。"""
    removed = kept = freed = 0
    for sym in symbols:
        mkt = "sh" if sym.endswith("XSHG") else "sz"
        code = mkt + sym.split(".")[0]
        path = os.path.join(vipdoc, mkt, "minline", code + ".lc1")
        if not os.path.exists(path):
            continue
        last = int(last_ts.get(sym, 0))
        if last <= 0 or last_record_ts(path) > last:
            kept += 1                      # 归档没覆盖住（或解析失败）：不删
            continue
        try:
            sz = os.path.getsize(path)
            if not dry_run:
                os.remove(path)
            removed += 1
            freed += sz
        except OSError:
            kept += 1                      # 被占用/无权限：保留
    return removed, kept, freed


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--archive", default=ARCHIVE)
    ap.add_argument("--vipdoc", default=VIPDOC)
    ap.add_argument("--workers", type=int, default=4)
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--purge-lc1", action="store_true",
                    help="处理完后删除内容已被归档完全覆盖的 lc1（仅索引内 sh/sz 票）")
    ap.add_argument("--prefer-lc1", action="store_true",
                    help="重叠区以通达信为准：lc1 与归档同一时刻的值不一致时用 lc1 覆盖")
    ap.add_argument("--init", action="store_true", help="只生成/刷新 state.json")
    args = ap.parse_args()

    if args.init:
        st = write_state(args.archive)
        log("state.json: covered_until=%s files=%d rows=%.3fB -> %s"
            % (st["covered_until_iso"], st["files"], st["rows"] / 1e9, args.archive))
        return

    state_path = os.path.join(args.archive, STATE_NAME)
    state = None
    if os.path.exists(state_path):
        state = json.load(open(state_path, encoding="utf-8"))
    idx = json.load(open(os.path.join(args.archive, "index.json"), encoding="utf-8"))
    symbols = idx["symbols"]
    shard_of = idx["shard_of"]
    rank = {s: i for i, s in enumerate(symbols)}

    if not state or "last_ts" not in state:
        log("state.json 缺少按票 last_ts -> 全量扫描归档（约数分钟）")
        info = scan_archive(args.archive)
        state = state or {}
        state.update({
            "version": 2,
            "covered_until": info["covered_until"],
            "covered_until_iso": info["covered_until_iso"],
            "files": info["files"],
            "symbols": len(symbols),
            "rows": info["rows"],
            "last_ts": {s: int(t) for s, t in info["last_ts"].items()},
        })
    last_ts = {s: int(t) for s, t in state["last_ts"].items()}
    log("covered_until=%s, 按票末根已就绪 (%d 票)"
        % (state.get("covered_until_iso", "?"), len(last_ts)))

    t0 = time.time()
    new_bars, missing = collect_new_bars(args.vipdoc, symbols, last_ts)
    log("lc1 scan: %d symbols with new bars, %d missing lc1, %.0fs"
        % (len(new_bars), missing, time.time() - t0))
    if not new_bars:
        log("nothing to append")
        if not args.dry_run:
            state["updated_at"] = datetime.now(BJ).isoformat(timespec="seconds")
            save_state(args.archive, state)
        if args.purge_lc1:
            rm, kept, freed = purge_covered_lc1(args.vipdoc, symbols, last_ts, args.dry_run)
            log("purge lc1: removed=%d kept=%d freed=%.1f MiB%s"
                % (rm, kept, freed / 2**20, " (dry-run)" if args.dry_run else ""))
        return

    by_file = {}
    for sym, arr in new_bars.items():
        by_file.setdefault(shard_of[rank[sym]], {})[sym] = arr

    total_appended = 0
    total_replaced = 0
    t1 = time.time()
    results = []
    if args.workers > 1 and len(by_file) > 1:
        from concurrent.futures import ProcessPoolExecutor
        with ProcessPoolExecutor(max_workers=args.workers) as ex:
            futs = [ex.submit(merge_file, args.archive, k, v, args.dry_run,
                              args.vipdoc, args.prefer_lc1, {s: last_ts.get(s, 0) for s in v})
                    for k, v in sorted(by_file.items())]
            results = [fu.result() for fu in futs]
    else:
        results = [merge_file(args.archive, k, v, args.dry_run,
                              args.vipdoc, args.prefer_lc1, {s: last_ts.get(s, 0) for s in v})
                   for k, v in sorted(by_file.items())]
    for r in results:
        total_appended += r["appended"]
        total_replaced += r["replaced"]
        log("shard %03d old=%d +%d replaced=%d  %.0f->%.0fMiB leftover=%d %s"
            % (r["file"], r["old"], r["appended"], r["replaced"],
               r["size_before"] / 2**20, r["size_after"] / 2**20, r["leftover"],
               "(dry)" if args.dry_run else ""))
    log("append done: files=%d bars=%d replaced=%d elapsed=%.0fs%s"
        % (len(by_file), total_appended, total_replaced, time.time() - t1,
           " (dry-run)" if args.dry_run else ""))

    if not args.dry_run:
        for r in results:
            for s, t in r["last_ts"].items():
                last_ts[s] = max(last_ts.get(s, 0), int(t))
        state["version"] = 2
        state["last_ts"] = last_ts
        state["rows"] = int(state.get("rows", 0)) + total_appended
        mx = max(last_ts.values()) if last_ts else 0
        if mx:
            state["covered_until"] = int(datetime.fromtimestamp(mx / 1000, BJ).strftime("%Y%m%d"))
            state["covered_until_iso"] = datetime.fromtimestamp(mx / 1000, BJ).strftime("%Y-%m-%d")
        state["updated_at"] = datetime.now(BJ).isoformat(timespec="seconds")
        save_state(args.archive, state)
        log("state updated: covered_until=%s rows=%.3fB"
            % (state["covered_until_iso"], state["rows"] / 1e9))
        if args.purge_lc1:
            rm, kept, freed = purge_covered_lc1(args.vipdoc, symbols, last_ts, dry_run=False)
            log("purge lc1: removed=%d kept=%d freed=%.1f MiB"
                % (rm, kept, freed / 2**20))


if __name__ == "__main__":
    main()