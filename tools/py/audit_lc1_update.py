# 审计：通达信 lc1 新数据能否接上归档（接续性 / 日期完整 / 每日根数 / 重叠一致性）。
# 只读，不修改任何文件。
import os
import sys
import json
from datetime import datetime, timezone, timedelta

import numpy as np
import pandas as pd
import pyarrow as pa
import pyarrow.parquet as pq
import pyarrow.compute as pc

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import append_lc1_update as ap

ARCHIVE = ap.ARCHIVE
VIPDOC = ap.VIPDOC
BJ = ap.BJ


def load_archive_symbol(pf, sym):
    """读分片中某票的全部行（row-group 剪枝）"""
    tables = []
    for rg in range(pf.metadata.num_row_groups):
        try:
            st = pf.metadata.row_group(rg).column(1).statistics
        except Exception:
            st = None
        if st is not None and st.has_min_max and (st.max < sym or st.min > sym):
            continue
        tb = pf.read_row_group(rg)
        sy = tb.column("symbol")
        if pa.types.is_dictionary(sy.type):
            sy = sy.cast(pa.string())
        t2 = tb.filter(pc.equal(sy, sym))
        if t2.num_rows:
            tables.append(t2)
    if not tables:
        return None
    return pa.concat_tables(tables).to_pandas()


def main():
    state = json.load(open(os.path.join(ARCHIVE, "state.json"), encoding="utf-8"))
    last_ts = {s: int(t) for s, t in state["last_ts"].items()}
    idx = json.load(open(os.path.join(ARCHIVE, "index.json"), encoding="utf-8"))
    symbols, shard_of = idx["symbols"], idx["shard_of"]
    log = ap.log

    log("covered_until=%s  按票末根=%d 票" % (state.get("covered_until_iso"), len(last_ts)))

    new = {}          # sym -> (ts array, day array)
    no_new = 0
    missing = 0
    for sym in symbols:
        mkt = "sh" if sym.endswith("XSHG") else "sz"
        path = os.path.join(VIPDOC, mkt, "minline", mkt + sym.split(".")[0] + ".lc1")
        if not os.path.exists(path):
            missing += 1
            continue
        last = last_ts.get(sym, 0)
        if ap.last_record_ts(path) <= last:
            no_new += 1
            continue
        arr = ap.lc1_to_arrays(path)
        if arr is None:
            continue
        arr = ap.fold_0930(arr)
        mask = arr["ts"] > last
        if not mask.any():
            no_new += 1
            continue
        ts = arr["ts"][mask]
        day = (pd.to_datetime(ts + ap.BJ_OFFSET_MS, unit="ms")
               .strftime("%Y-%m-%d").to_numpy())
        new[sym] = (ts, day)
    log("有新增的票=%d  无新增=%d  缺 lc1=%d" % (len(new), no_new, missing))
    if not new:
        log("lc1 没有晚于归档的新数据")
        return

    # 全局交易日历：在 >=90% 有新增的票里出现的日期
    day_counts = {}
    for _, day in new.values():
        for d in np.unique(day):
            day_counts[d] = day_counts.get(d, 0) + 1
    cal = sorted(d for d, c in day_counts.items() if c >= 0.9 * len(new))
    log("新交易日历(%d 天): %s" % (len(cal), ", ".join(cal)))

    # 接续性：样例票 归档末根 → 新增首根
    for sym in ["000001.XSHE", "600000.XSHG", "300750.XSHE"]:
        if sym in new:
            ts = new[sym][0]
            a_end = last_ts.get(sym, 0)
            fmt = lambda t: datetime.fromtimestamp(t / 1000, BJ).strftime("%Y-%m-%d %H:%M")
            log("接续 %-11s 归档末根 %s -> 新首根 %s（间隔 %d 根，从 %s 起共 %d 个交易日）"
                % (sym, fmt(a_end), fmt(int(ts[0])),
                   int(((ts > a_end).sum())), new[sym][1][0], len(np.unique(new[sym][1]))))

    # 每日根数
    bad = []
    for sym, (ts, day) in new.items():
        u, c = np.unique(day, return_counts=True)
        b = [(str(d), int(n)) for d, n in zip(u, c) if n != 240]
        if b:
            bad.append((sym, b))
    log("每日根数：非 240 的票日=%d 条；样例：" % sum(len(b) for _, b in bad))
    for sym, b in bad[:5]:
        log("  %-12s %s" % (sym, b[:3]))

    # 日期缺失（相对全局日历；停牌票会缺）
    miss = []
    for sym, (ts, day) in new.items():
        absent = [d for d in cal if d not in set(day)]
        if absent:
            miss.append((sym, absent))
    log("相对日历缺日的票=%d（若无整日停牌应为 0）" % len(miss))
    for sym, absent in miss[:5]:
        log("  %-12s 缺 %d 天: %s" % (sym, len(absent), absent[:4]))

    # 重叠区一致性：对比 lc1 与归档在重叠窗口（归档末 2 个交易日）的值
    import collections
    checked = 0
    mismatch = 0
    for sym in ["000001.XSHE", "600000.XSHG", "300750.XSHE", "601398.XSHG"]:
        if sym not in new:
            continue
        mkt = "sh" if sym.endswith("XSHG") else "sz"
        path = os.path.join(VIPDOC, mkt, "minline", mkt + sym.split(".")[0] + ".lc1")
        full = ap.fold_0930(ap.lc1_to_arrays(path))
        end = last_ts.get(sym, 0)
        sel = full["ts"] <= end
        lc1_over = {int(t): (o, h, l, c, v) for t, o, h, l, c, v in
                    zip(full["ts"][sel], full["open"][sel], full["high"][sel],
                        full["low"][sel], full["close"][sel], full["volume"][sel])}
        shard = os.path.join(ARCHIVE, "shard_%03d.parquet" % shard_of[symbols.index(sym)])
        df = load_archive_symbol(pq.ParquetFile(shard), sym)
        tail = df[df.ts >= end - 2 * 86400000]     # 归档末 2 天
        for t, o, h, l, c, v in zip(tail.ts, tail.open, tail.high, tail.low, tail.close, tail.volume):
            if int(t) in lc1_over:
                checked += 1
                lo = lc1_over[int(t)]
                if abs(lo[0] - o) > 1e-6 or abs(lo[1] - h) > 1e-6 or abs(lo[2] - l) > 1e-6 \
                        or abs(lo[3] - c) > 1e-6 or abs(lo[4] - v) > 0.5:
                    mismatch += 1
    log("重叠区一致性：对比 %d 根，值不一致 %d 根" % (checked, mismatch))

    total_new = sum(len(ts) for ts, _ in new.values())
    log("合计新增 bar=%d（若全部接上，追加后应正好增加该数）" % total_new)


if __name__ == "__main__":
    main()