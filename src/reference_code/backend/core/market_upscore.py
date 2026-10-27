"""全市场「上涨得分比例」指标（每日一值，后复权口径）。

计分规则（按当日涨幅 pct%，pct = 后复权 1 日收益 × 100）
（2026-10-17 用户定稿，下跌与上涨**对称取正幅度分**，不取负）：
  |pct| < 0.1            -> 0 分
  0.1 <= pct < 1         -> 1 分
  1   <= pct < 2         -> 2 分
  ...（每 +1% 多 1 分）...
  8   <= pct < 9         -> 9 分
  pct >= 9               -> 10 分（封顶）
  下跌完全对称：-1 <= pct < -0.1 -> 1 分，pct <= -9 -> 10 分（幅度分，恒为正）
即：score = 0 if |pct|<0.1 else min(floor(|pct|)+1, 10)。

每日四个口径（U = 上涨票得分和，D = 下跌票得分和，均为正数）：
  score_ratio = U / (U + D)   ∈ [0, 1]   得分幅度口径：普涨→1，普跌→0，多空均衡→0.5
                                          （|pct|<0.1 的票不参与两侧）
  count_ratio = up_n / n_valid  ∈ [0, 1]  上涨家数占比：pct>0 即算上涨（每票 1 分），
                                          分母 = 当日全部交易票数（含 |pct|<0.1 的平盘/微动票）

口径与数据源：
- 非停牌：当日 return_cache 有 ret1（非 NaN）——停牌/未上市/上市首日无前收自动剔除。
- 数据源：直接复用 return_cache 的 N=1 列（个股后复权 1 日收益，与 RPS 同源同口径），
  不再读 .day；增量挂在 refresh_all_rps() 之后（此时 return_cache 已更新、meta 已刷新）。

存储 tdx_cache/mkt_score/upscore.bin（MSC1 v3）：
  header: magic 4s + version u32(=3) + rows u32
  body  : dates int32[rows] + up_sum float32 + down_sum float32
          + up_count int32 + down_count int32 + n_valid int32
          + score_ratio float32 + count_ratio float32   （后五列均 [rows]）

用法：
    python -m backend.core.market_upscore            # 增量（缓存已最新则秒回）
    python -m backend.core.market_upscore --full     # 强制全量重算
"""

import os
import struct

import numpy as np

from backend.core import return_cache as rc
from backend.core.rps_series_cache import read_rps_meta

MKT_SCORE_DIR = os.path.join(rc.CACHE_DIR, "mkt_score")
UPSCORE_PATH = os.path.join(MKT_SCORE_DIR, "upscore.bin")

MAGIC = b"MSC1"
VERSION = 3          # v3：新增上涨家数占比（up_count/down_count/count_ratio）

# ── 计分分档参数（2026-10-17 定稿；调整只改这两个常量）──
SCORE_LOW = 0.1    # 1 分档起点（百分数幅度）；|pct| 低于此得 0 分（首档 [0.1,1) 宽 0.9）
MAX_SCORE = 10     # 封顶分（±10 分档起点 = MAX_SCORE - 1 = 9.0）

# 个股收益缓存的目录（与 rc.STOCK_DIR 同源，这里独立命名以免语义混淆）
_SRC_DIR = rc.STOCK_DIR


def upscore_from_pct(pct):
    """向量化计分（**幅度分，恒非负**；涨跌对称）。pct: 百分数数组，NaN 保留。

    规则：|pct|<0.1 → 0；否则 min(floor(|pct|)+1, 10)。
    （上涨/下跌票都用本函数；方向由调用方按 pct 正负分组。）
    """
    pct = np.asarray(pct, dtype=np.float64)
    mag = np.abs(pct)
    s = np.minimum(np.floor(mag) + 1.0, float(MAX_SCORE))
    s[mag < SCORE_LOW] = 0.0
    s[np.isnan(pct)] = np.nan
    return s


def _aggregate_day(pct):
    """单日涨幅百分数序列 -> (U, D, up_n, down_n, score_ratio, count_ratio)。

    U = 幅度得分和（|pct|>=0.1 的票），D = 下跌票幅度得分和（恒正）；
    up_n = 上涨家数（pct>0 严格大于零，与 0.1 门槛无关）；
    score_ratio = U/(U+D)（|pct|<0.1 不参与）；count_ratio = up_n / 当日交易票数。
    """
    p = np.asarray(pct, dtype=np.float64)
    p = p[~np.isnan(p)]
    n = len(p)
    s = upscore_from_pct(p)
    U = float(s[p > 0].sum())
    D = float(s[p < 0].sum())
    up_n = int((p > 0).sum())
    down_n = int((p < 0).sum())
    tot_s = U + D
    sr = U / tot_s if tot_s > 0 else float("nan")
    cr = up_n / n if n > 0 else float("nan")
    return U, D, up_n, down_n, sr, cr


def read_market_upscore(path=UPSCORE_PATH):
    """读序列缓存。返回 (dates, up_sum, down_sum, up_count, down_count, n_valid,
    score_ratio, count_ratio)。旧版本格式抛 ValueError（触发全量重建）。"""
    with open(path, "rb") as f:
        magic, ver, rows = struct.unpack("<4sII", f.read(12))
        if magic != MAGIC:
            raise ValueError(f"magic 不匹配: {magic!r}")
        if ver != VERSION:
            raise ValueError(f"版本不匹配: 文件 v{ver} != 代码 v{VERSION}（需 --full 重建）")
        dates = np.frombuffer(f.read(4 * rows), dtype="<i4")
        up_sum = np.frombuffer(f.read(4 * rows), dtype="<f4").astype(np.float64)
        down_sum = np.frombuffer(f.read(4 * rows), dtype="<f4").astype(np.float64)
        up_count = np.frombuffer(f.read(4 * rows), dtype="<i4").astype(np.int64)
        down_count = np.frombuffer(f.read(4 * rows), dtype="<i4").astype(np.int64)
        n_valid = np.frombuffer(f.read(4 * rows), dtype="<i4").astype(np.int64)
        score_ratio = np.frombuffer(f.read(4 * rows), dtype="<f4").astype(np.float64)
        count_ratio = np.frombuffer(f.read(4 * rows), dtype="<f4").astype(np.float64)
    return dates, up_sum, down_sum, up_count, down_count, n_valid, score_ratio, count_ratio


def write_market_upscore(path, dates, up_sum, down_sum, up_count, down_count, n_valid,
                         score_ratio, count_ratio):
    """原子写序列缓存。所有列与 dates 等长。"""
    rows = len(dates)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = path + ".tmp"
    with open(tmp, "wb") as f:
        f.write(struct.pack("<4sII", MAGIC, VERSION, rows))
        f.write(np.ascontiguousarray(np.asarray(dates, dtype="<i4")).tobytes())
        f.write(np.ascontiguousarray(np.asarray(up_sum, dtype="<f4")).tobytes())
        f.write(np.ascontiguousarray(np.asarray(down_sum, dtype="<f4")).tobytes())
        f.write(np.ascontiguousarray(np.asarray(up_count, dtype="<i4")).tobytes())
        f.write(np.ascontiguousarray(np.asarray(down_count, dtype="<i4")).tobytes())
        f.write(np.ascontiguousarray(np.asarray(n_valid, dtype="<i4")).tobytes())
        f.write(np.ascontiguousarray(np.asarray(score_ratio, dtype="<f4")).tobytes())
        f.write(np.ascontiguousarray(np.asarray(count_ratio, dtype="<f4")).tobytes())
    os.replace(tmp, path)


def _iter_stock_ret1():
    """逐票产出 (code, dates:int64[n], ret1:float64[n])。ret1 取 N_LIST 中 N=1 所在列。"""
    if not os.path.isdir(_SRC_DIR):
        return
    idx1 = list(rc.N_LIST).index(1)  # N=1 在收益缓存中的列位（当前为 0）
    for fn in sorted(os.listdir(_SRC_DIR)):
        if not fn.endswith(".bin"):
            continue
        try:
            d, a, nl = rc.read_entity_file(os.path.join(_SRC_DIR, fn))
        except Exception:
            continue
        if a.shape[0] == 0:
            continue
        col = list(int(x) for x in nl).index(1) if 1 in [int(x) for x in nl] else idx1
        yield fn[:-4], np.asarray(d, dtype=np.int64), np.ascontiguousarray(a[:, col], dtype=np.float64)


def build_market_upscore(incremental=True, progress_cb=None):
    """构建/追加全市场上涨得分比例序列。返回统计 dict。

    - skip  : 缓存末日 >= return_cache 当前末日（据 rps meta 的 stock end_date）→ 秒回。
    - append: 有新增交易日 → 全量读收益缓存、仅对新增日聚合、追加（历史行复用）。
    - full  : 强制全量重算（--full 或无缓存/列数异常）。
    """
    meta = read_rps_meta()
    sec = meta.get("stock") or {}
    rc_end = sec.get("end_date")

    old = None
    if incremental and os.path.exists(UPSCORE_PATH):
        try:
            old = read_market_upscore(UPSCORE_PATH)
            if len(old[0]) == 0:
                old = None
        except Exception:
            old = None

    last = int(old[0][-1]) if old is not None else None
    if incremental and old is not None and rc_end is not None and last >= int(rc_end):
        return {"rows": len(old[0]), "mode": "skip", "end_date": int(last)}

    # 读全部个股 ret1（读是大头），收集到 日期 -> [当日各票涨幅百分数]
    t_all = {}
    n_files = 0
    for code, d, ret1 in _iter_stock_ret1():
        n_files += 1
        # 只保留有值（非 NaN）的 (date, ret1)；ret1 小数收益 ×100 转百分数（计分函数口径）
        mask = ~np.isnan(ret1)
        for dt, v in zip(d[mask].tolist(), ret1[mask].tolist()):
            t_all.setdefault(dt, []).append(v * 100.0)
        if progress_cb and n_files % 500 == 0:
            progress_cb("load", n_files, 0)
    if not t_all:
        return {"rows": 0, "mode": "none"}

    if incremental and old is not None and last is not None:
        new_dates = np.array(sorted(dt for dt in t_all if dt > last), dtype=np.int64)
        if new_dates.size == 0:
            return {"rows": len(old[0]), "mode": "skip", "end_date": int(last)}
        dates = np.concatenate([old[0], new_dates])
        # 新增日聚合（nv = 当日非停牌票数，含 |pct|<0.1 的中性票）
        us, ds, un, dn, nv, sr, cr = [], [], [], [], [], [], []
        for dt in new_dates.tolist():
            U, D, up_n, down_n, r_s, r_c = _aggregate_day(np.array(t_all[dt]))
            us.append(U); ds.append(D); un.append(up_n); dn.append(down_n)
            nv.append(len(t_all[dt])); sr.append(r_s); cr.append(r_c)
        up_sum = np.concatenate([old[1], np.array(us)])
        down_sum = np.concatenate([old[2], np.array(ds)])
        up_count = np.concatenate([old[3], np.array(un)])
        down_count = np.concatenate([old[4], np.array(dn)])
        n_valid = np.concatenate([old[5], np.array(nv)])
        score_ratio = np.concatenate([old[6], np.array(sr)])
        count_ratio = np.concatenate([old[7], np.array(cr)])
        mode = "append"
    else:
        dates = np.array(sorted(t_all.keys()), dtype=np.int64)
        us, ds, un, dn, nv, sr, cr = [], [], [], [], [], [], []
        for i, dt in enumerate(dates.tolist()):
            U, D, up_n, down_n, r_s, r_c = _aggregate_day(np.array(t_all[dt]))
            us.append(U); ds.append(D); un.append(up_n); dn.append(down_n)
            nv.append(len(t_all[dt])); sr.append(r_s); cr.append(r_c)
            if progress_cb and (i + 1) % 200 == 0:
                progress_cb("agg", i + 1, len(dates))
        up_sum = np.array(us); down_sum = np.array(ds)
        up_count = np.array(un); down_count = np.array(dn); n_valid = np.array(nv)
        score_ratio = np.array(sr); count_ratio = np.array(cr)
        mode = "full"

    write_market_upscore(UPSCORE_PATH, dates, up_sum, down_sum, up_count, down_count,
                         n_valid, score_ratio, count_ratio)
    return {"rows": len(dates), "mode": mode, "end_date": int(dates[-1]),
            "files": n_files, "start_date": int(dates[0])}


if __name__ == "__main__":
    import sys
    import time
    pcb = lambda s, d, tot: print(f"  {s}: {d}", flush=True)
    t0 = time.time()
    st = build_market_upscore(incremental="--full" not in sys.argv, progress_cb=pcb)
    print("完成:", st, "耗时", round(time.time() - t0, 1), "s")
