"""个股 / 行业指数 / 概念指数 每日 N 日 RPS 时间序列缓存（离线，横截面排名）。

基于 return_cache 中每只标的的 N 日涨幅（个股后复权、指数不复权），对各自「宇宙」
做横截面百分位排名，得到每个交易日每只标的的 N 日 RPS 值。每个标的存一个 .bin：

  头（20 + 4*N 字节）：
    magic   : 4s  = b"RPS1"
    version : uint32 = 1
    n_n     : uint32 = 列数
    n_rows  : uint32 = 行数（输出交易日数，从 START_DATE 起）
    n_list  : n_n * int32 = N 值列表（升序）
  体（每行 4 + 4*n_n 字节）：
    date    : int32  (YYYYMMDD)
    rps[0..n_n-1] : n_n * float32 （N 日 RPS，缺失=NaN）

三个独立宇宙（排名空间互不交叉）：
  - stock          : 全部 A 股个股之间排名
  - industry_index : 全部行业指数之间排名
  - concept_index  : 全部概念指数之间排名

RPS = 标的 ret_N 在「当日该宇宙全部标的 ret_N」中的百分位排名 * 100，method="average"。
剔除规则：当日某标的无数据（ret_N=NaN）→ 该格 NaN，rank 默认 na_option='keep'，
不占名次、不参与百分位分母（即「当日无数据的标的跳过/剔除」）。

输出时间范围：从 START_DATE(2023-01-03) 起到最新交易日。收益本身由 return_cache
从各标的第一根 K 线算起（全历史），故横截面排名口径不受 START_DATE 截断影响。

离线：仅读本地 return_cache，不联网。
"""

import os
import struct
import json

import numpy as np

from backend.core import return_cache as rc
from backend.core.rps_rank import rank_rows_pct

CACHE_DIR = rc.CACHE_DIR
RPS_DAILY_DIR = os.path.join(CACHE_DIR, "rps_daily")
STOCK_RPS_DIR = os.path.join(RPS_DAILY_DIR, "stocks")
IND_RPS_DIR = os.path.join(RPS_DAILY_DIR, "industries")
CONCEPT_RPS_DIR = os.path.join(RPS_DAILY_DIR, "concepts")

N_LIST = rc.N_LIST
N_COUNT = len(N_LIST)
MAGIC = b"RPS1"
VERSION = 1

START_DATE = 20230103  # 输出起始交易日（含）

UNIVERSES = {
    "stock": (rc.STOCK_DIR, STOCK_RPS_DIR),
    "industry_index": (rc.IND_DIR, IND_RPS_DIR),
    "concept_index": (rc.CONCEPT_DIR, CONCEPT_RPS_DIR),
}


# ─────────────────────────────────────────────
# 二进制读写
# ─────────────────────────────────────────────
def write_rps_file(path, dates, arr):
    """写入单标的 RPS 时间序列。dates:int (n,)；arr:float (n, N_COUNT)。"""
    n_rows, n_n = arr.shape
    if n_n != N_COUNT:
        raise ValueError(f"arr 列数 {n_n} != {N_COUNT}")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    dates_i32 = np.ascontiguousarray(dates.astype("<i4"))
    arr_f32 = np.ascontiguousarray(arr.astype("<f4"))
    tmp = path + ".tmp"
    with open(tmp, "wb") as f:
        f.write(struct.pack("<4sIII", MAGIC, VERSION, N_COUNT, n_rows))
        f.write(np.asarray(N_LIST, dtype="<i4").tobytes())
        f.write(dates_i32.tobytes())
        f.write(arr_f32.tobytes())
    os.replace(tmp, path)


def read_rps_file(path):
    """读取单标的 RPS 时间序列。返回 (dates:int32[n], arr:float32[n,N_COUNT], nlist)。"""
    with open(path, "rb") as f:
        head = f.read(4 + 4 + 4 + 4)
        magic, ver, n_n, n_rows = struct.unpack("<4sIII", head)
        if magic != MAGIC:
            raise ValueError(f"magic 不匹配: 读到 {magic!r}，期望 {MAGIC!r}")
        nlist = np.frombuffer(f.read(4 * n_n), dtype="<i4")
        dates = np.frombuffer(f.read(4 * n_rows), dtype="<i4")
        arr = np.frombuffer(f.read(4 * n_n * n_rows), dtype="<f4").reshape(n_rows, n_n)
    return dates, arr, nlist


# ─────────────────────────────────────────────
# meta（中央 _meta.json，嵌套：每个 section 记录起止日期）
# ─────────────────────────────────────────────
META_PATH = os.path.join(RPS_DAILY_DIR, "_meta.json")


def read_rps_meta():
    """读取中央 RPS 元数据（嵌套：{section:{start_date,end_date,count,n_list}}）。"""
    if os.path.exists(META_PATH):
        try:
            with open(META_PATH) as f:
                return json.load(f)
        except Exception:
            return {}
    return {}


def write_rps_meta(meta):
    os.makedirs(RPS_DAILY_DIR, exist_ok=True)
    with open(META_PATH, "w") as f:
        json.dump(meta, f, ensure_ascii=False)


def write_rps_meta_section(section, info):
    """合并写入单个 section 的元数据（不覆盖其它 section）。"""
    meta = read_rps_meta()
    meta[section] = info
    write_rps_meta(meta)


# ─────────────────────────────────────────────
# 宇宙实体枚举
# ─────────────────────────────────────────────
def _universe_entities(universe):
    """返回 (keys, paths, rps_dir)。keys 为标的键（个股=code，指数=_safe_name(name)）。"""
    src_dir, rps_dir = UNIVERSES[universe]
    if not os.path.isdir(src_dir):
        return [], [], rps_dir
    files = sorted(f for f in os.listdir(src_dir) if f.endswith(".bin"))
    keys = [f[:-4] for f in files]
    paths = [os.path.join(src_dir, f) for f in files]
    return keys, paths, rps_dir


# ─────────────────────────────────────────────
# 单宇宙构建
# ─────────────────────────────────────────────
def _load_universe_returns(universe):
    """读入某宇宙全部标的的 return_cache。返回 (keys, loads)，loads:{key:(dates,arr)}。"""
    keys, paths, _ = _universe_entities(universe)
    loads = {}
    for key, path in zip(keys, paths):
        try:
            d, a, _ = rc.read_entity_file(path)
            loads[key] = (np.asarray(d, dtype=np.int64), np.ascontiguousarray(a))
        except Exception:
            continue
    return list(loads.keys()), loads


def _global_out_days(loads):
    """全局输出日期轴（>= START_DATE），升序。"""
    all_d = set()
    for d, _ in loads.values():
        all_d |= set(int(x) for x in d.tolist())
    return np.array(sorted(x for x in all_d if x >= START_DATE), dtype=np.int64)


def _sample_columns_mismatch(sample_path, col_count_getter):
    """N_LIST 列数变更守卫：抽样读一个已有缓存文件，列数与当前 N_COUNT 不符 → True。

    文件不存在/读失败分别按「无需强制」/「作废强制全量」处理。组内宇宙可传入
    适配的 col_count_getter（如组文件取 rps.shape[2]）复用同一判定。
    """
    if not os.path.exists(sample_path):
        return False
    try:
        return col_count_getter(sample_path) != N_COUNT
    except Exception:
        return True


def _cross_section_full(universe, key_list, loads, out_days, progress_cb=None):
    """全量：对全部输出日做横截面排名并逐标的写盘。"""
    _, rps_dir = UNIVERSES[universe]
    num_keys = len(key_list)
    out = {k: np.full((len(out_days), N_COUNT), np.nan, dtype=np.float32) for k in key_list}
    for ni in range(N_COUNT):
        # M[date, entity] = 该日该标的的 ret_N（NaN=当日无数据，排名时自动剔除）
        M = np.full((len(out_days), num_keys), np.nan, dtype=np.float32)
        for ci, k in enumerate(key_list):
            d_k = loads[k][0]
            mask = d_k >= START_DATE
            d_sub = d_k[mask]
            if d_sub.size:
                pos = np.searchsorted(out_days, d_sub)
                M[pos, ci] = loads[k][1][mask, ni]
        R = rank_rows_pct(M).astype(np.float32)
        for ci, k in enumerate(key_list):
            out[k][:, ni] = R[:, ci]
    total = num_keys
    for i, k in enumerate(key_list):
        write_rps_file(os.path.join(rps_dir, f"{k}.bin"), out_days, out[k])
        if progress_cb and (i + 1) % 500 == 0:
            progress_cb(universe, i + 1, total)
    if progress_cb:
        progress_cb(universe, total, total)


def _write_universe_meta(universe, end_date, num_keys):
    """写中央 _meta.json 的单个 section（起止日期/数量/周期）。"""
    write_rps_meta_section(
        universe,
        {
            "start_date": START_DATE,
            "end_date": end_date,
            "count": num_keys,
            "n_list": list(N_LIST),
        },
    )


def build_universe(universe, progress_cb=None, incremental=True):
    """计算某宇宙每日 N 日 RPS 时间序列并落盘。

    universe: 'stock' | 'industry_index' | 'concept_index'
    三种模式：
    - skip   : incremental 且 return_cache 未新增交易日 → 秒回，不碰磁盘。
    - append : incremental 且仅新增交易日 → 只对新增日做横截面追加，历史行复用。
    - full   : 强制全量（incremental=False，或缓存列数与 N_COUNT 不符）。
    """
    key_list, loads = _load_universe_returns(universe)
    if not key_list:
        return {universe: 0, "days": 0, "mode": "none"}
    out_days = _global_out_days(loads)
    if out_days.size == 0:
        return {universe: len(key_list), "days": 0, "mode": "empty"}

    _, rps_dir = UNIVERSES[universe]
    meta = read_rps_meta()
    sec = meta.get(universe)
    last = sec.get("end_date") if isinstance(sec, dict) else None
    rc_max = max(int(loads[k][0][-1]) for k in key_list)

    force_full = _sample_columns_mismatch(
        os.path.join(rps_dir, f"{key_list[0]}.bin"),
        lambda p: len(read_rps_file(p)[2]),
    )

    if (not force_full) and incremental and last is not None and rc_max <= int(last):
        return {universe: len(key_list), "days": 0, "mode": "skip", "end_date": last}

    if (not force_full) and incremental and last is not None and rc_max > int(last):
        # 仅有新增交易日：只对新增日做横截面并追加到各标的文件（不重算历史）
        union = set()
        for d, _ in loads.values():
            union |= set(int(x) for x in d.tolist())
        new_dates = sorted(x for x in union if x > int(last) and x >= START_DATE)
        if new_dates:
            append_dates_universe(universe, new_dates, progress_cb=progress_cb)
            mode = "append"
        else:
            mode = "skip"
        end_date = int(rc_max)
    else:
        _cross_section_full(universe, key_list, loads, out_days, progress_cb)
        mode = "full"
        end_date = int(out_days[-1])

    _write_universe_meta(universe, end_date, len(key_list))
    return {
        universe: len(key_list),
        "days": int(out_days.size),
        "mode": mode,
        "end_date": end_date,
    }


def append_dates_universe(universe, new_dates, progress_cb=None):
    """把若干新增交易日（new_dates，升序 int 数组）的横截面 RPS 追加到各标的文件。

    仅对新增日期做排名（不重算历史），按标的逐文件追加。当日无数据的标的该日
    RPS=NaN（自动剔除、不参与排名分母）。前提：return_cache 已含这些新增日的收益。

    注意：这里读取的是「已有 RPS 文件」(rps_dir) 作为历史，新增日的收益从
    return_cache 源 (src_dir) 取，二者必须分清，否则会整段覆盖而非追加。
    """
    src_dir, rps_dir = UNIVERSES[universe]
    keys, paths, _ = _universe_entities(universe)  # paths 指向 return_cache 源
    if not keys:
        return

    # 已有 RPS 文件（历史）
    rps_loads = {}
    for key in keys:
        rps_path = os.path.join(rps_dir, f"{key}.bin")
        try:
            d, a, _ = read_rps_file(rps_path)
            rps_loads[key] = (np.asarray(d, dtype=np.int64), np.ascontiguousarray(a))
        except Exception:
            rps_loads[key] = None

    # return_cache 源（取新增日收益）
    src_loads = {}
    for key, path in zip(keys, paths):
        try:
            d, a, _ = rc.read_entity_file(path)
            src_loads[key] = (np.asarray(d, dtype=np.int64), np.ascontiguousarray(a))
        except Exception:
            src_loads[key] = None

    key_list = keys
    num_keys = len(key_list)
    new_dates = np.asarray(sorted(set(int(x) for x in new_dates)), dtype=np.int64)
    if new_dates.size == 0:
        return

    # 新日期横截面排名（仅算新增日，不碰历史）
    out_new = {
        k: np.full((len(new_dates), N_COUNT), np.nan, dtype=np.float32)
        for k in key_list
    }
    for ni in range(N_COUNT):
        M = np.full((len(new_dates), num_keys), np.nan, dtype=np.float32)
        for ci, k in enumerate(key_list):
            s = src_loads[k]
            if s is None:
                continue
            d_k, a_k = s
            mask = np.isin(d_k, new_dates)
            if not mask.any():
                continue
            pos = np.searchsorted(new_dates, d_k[mask])
            M[pos, ci] = a_k[mask, ni]
        R = rank_rows_pct(M).astype(np.float32)
        for ci, k in enumerate(key_list):
            out_new[k][:, ni] = R[:, ci]

    total = num_keys
    for i, k in enumerate(key_list):
        rl = rps_loads[k]
        if rl is None:
            continue  # 该标的尚无 RPS 文件（新增标的需全量，这里跳过）
        old_d, old_a = rl
        src = src_loads[k]
        if src is None:
            continue
        have = np.isin(new_dates, src[0])  # 该标的在 return_cache 实际拥有的新增日
        nd = new_dates[have]
        if nd.size == 0:
            continue
        na = out_new[k][have]
        combined_d = np.concatenate([old_d.astype("<i4"), nd.astype("<i4")])
        combined_a = np.concatenate([old_a, na], axis=0)
        write_rps_file(os.path.join(rps_dir, f"{k}.bin"), combined_d, combined_a)
        if progress_cb and (i + 1) % 500 == 0:
            progress_cb(universe, i + 1, total)
    if progress_cb:
        progress_cb(universe, total, total)


def build_all(progress_cb=None, incremental=True, universes=None):
    """计算全部（或指定）宇宙每日 N 日 RPS 时间序列并落盘。

    universes: list，默认全部三个 ['stock','industry_index','concept_index']。
    incremental=True：已覆盖则秒回；False：强制全量重算横截面。
    """
    universes = universes or list(UNIVERSES.keys())
    stats = {}
    for u in universes:
        stats[u] = build_universe(u, progress_cb=progress_cb, incremental=incremental)
    return stats
