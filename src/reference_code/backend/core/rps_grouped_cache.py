"""行业内个股 / 概念内个股 每日 N 日 RPS 时间序列缓存（离线，组内横截面排名）。

与 rps_series_cache 的三套「跨标的横截面」不同，这两套是「组内横截面」：

  - stock_industry : 每只个股只和「自己所属行业」的其它个股排名（如银行 42 只内部排）。
  - stock_concept  : 每只个股只和「自己所属每个概念」的其它成分股排名（一票多概念多行）。

排名口径：组内每只个股的 N 日收益（后复权，来自 return_cache）在「当日该组全部成员
N 日收益」中的百分位排名 *100，method="average"。当日某成员无数据(ret_N=NaN) → 该格
NaN，不参与排名分母（即「当日无数据的个股跳过/剔除」）。

存储（每组一个 .bin，GRP1 magic）：
  头（20 + 4*N + 8*K + 4*D 字节）：
    magic    : 4s  = b"GRP1"
    version  : uint32 = 1
    n_n      : uint32 = N 列数
    n_rows   : uint32 = K 成员数
    n_dates  : uint32 = D 交易日数
    n_list   : n_n * int32         (N 值，升序)
    members  : K * 8 字节          (成员代码，空格补齐到 8 字符，ASCII)
    dates    : D * int32           (YYYYMMDD)
  体（D*K*N*4 字节，date-major）：
    rps[d][k][n] : float32         (第 d 日、第 k 个成员、第 n 档 N 的 RPS，缺失=NaN)

时间范围：从 START_DATE(2023-01-03) 起到最新交易日（与三套横截面宇宙一致）。
离线：仅读本地 return_cache，不联网。
"""

import os
import struct
import json
import time as _time

import numpy as np

from backend.core import return_cache as rc
from backend.core import sector_source as ss
from backend.core.rps_rank import rank_rows_pct
from backend.core.rps_series_cache import (
    N_LIST,
    N_COUNT,
    START_DATE,
    RPS_DAILY_DIR,
    read_rps_meta,
    write_rps_meta_section,
    _sample_columns_mismatch,
)

GRP_DIR_STOCK_IND = os.path.join(RPS_DAILY_DIR, "stock_industry")
GRP_DIR_STOCK_CON = os.path.join(RPS_DAILY_DIR, "stock_concept")

MAGIC = b"GRP1"
VERSION = 1
CODE_LEN = 8  # 成员代码固定 8 字节（sh/sz/bj + 6 位代码）

SCOPE_DIRS = {
    "stock_industry": GRP_DIR_STOCK_IND,
    "stock_concept": GRP_DIR_STOCK_CON,
}


# ─────────────────────────────────────────────
# 二进制读写（每组一个文件）
# ─────────────────────────────────────────────
def write_group_file(path, dates, members, rps):
    """写入单组 RPS。dates:int[n_dates]；members:list[str]；rps:float[n_dates,n_members,N]。"""
    D, K, N = rps.shape
    if N != N_COUNT:
        raise ValueError(f"rps 列数 {N} != {N_COUNT}")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    dates_i32 = np.ascontiguousarray(dates.astype("<i4"))
    members_b = b"".join(
        c.encode("ascii")[:CODE_LEN].ljust(CODE_LEN, b" ") for c in members
    )
    rps_f32 = np.ascontiguousarray(rps.astype("<f4"))
    tmp = path + ".tmp"
    with open(tmp, "wb") as f:
        f.write(struct.pack("<4sIIII", MAGIC, VERSION, N_COUNT, K, D))
        f.write(np.asarray(N_LIST, dtype="<i4").tobytes())
        f.write(members_b)
        f.write(dates_i32.tobytes())
        f.write(rps_f32.tobytes())
    os.replace(tmp, path)


def read_group_file(path):
    """读取单组 RPS。返回 (dates:int32[D], members:list[str], rps:float32[D,K,N])。"""
    with open(path, "rb") as f:
        head = f.read(4 + 4 + 4 + 4 + 4)
        magic, ver, n_n, K, D = struct.unpack("<4sIIII", head)
        if magic != MAGIC:
            raise ValueError(f"magic 不匹配: 读到 {magic!r}，期望 {MAGIC!r}")
        nlist = np.frombuffer(f.read(4 * n_n), dtype="<i4")
        members_b = f.read(K * CODE_LEN)
        members = [
            members_b[i * CODE_LEN : (i + 1) * CODE_LEN].decode("ascii").strip()
            for i in range(K)
        ]
        dates = np.frombuffer(f.read(4 * D), dtype="<i4")
        rps = np.frombuffer(f.read(4 * n_n * K * D), dtype="<f4").reshape(D, K, n_n)
    return dates, members, rps


# ─────────────────────────────────────────────
# 依赖数据加载
# ─────────────────────────────────────────────
def _load_all_stock_returns():
    """载入全部个股 return_cache（仅保留 >= START_DATE 段），返回 {code:(dates,arr)}。"""
    out = {}
    d = rc.STOCK_DIR
    if not os.path.isdir(d):
        return out
    for fn in sorted(os.listdir(d)):
        if not fn.endswith(".bin"):
            continue
        code = fn[:-4]
        try:
            dd, aa, _ = rc.read_entity_file(os.path.join(d, fn))
        except Exception:
            continue
        dd = np.asarray(dd, dtype=np.int64)
        mask = dd >= START_DATE
        out[code] = (dd[mask], np.ascontiguousarray(aa[mask]))
    return out


def _global_calendar(stock_data):
    """全市场交易日轴（>= START_DATE），升序去重。"""
    all_d = set()
    for d, _ in stock_data.values():
        all_d.update(int(x) for x in d.tolist())
    return np.array(sorted(x for x in all_d if x >= START_DATE), dtype=np.int64)


def _members_returns_matrix(members, dates, stock_data):
    """构建 (D, K, N) 收益张量：第 d 日、第 k 个成员、第 n 档 N 的 ret_N（NaN=无数据）。

    全量（全量日期轴）与追加（新增日期轴）共用，区别只在传入哪个日期轴。
    """
    D, K = len(dates), len(members)
    M = np.full((D, K, N_COUNT), np.nan, dtype=np.float64)
    for j, code in enumerate(members):
        dloc, aloc = stock_data.get(code, (None, None))
        if dloc is None:
            continue
        pos = np.searchsorted(dates, dloc)
        M[pos, j, :] = aloc
    return M


def rank_group(M):
    """M:(D,K,N) -> RPS:(D,K,N)。对每 (日期,N) 沿成员维做百分位排名*100，NaN 保留。

    注意 reshape 正确性：须先把成员维换到最后一维再展平，使每一行恰好是
    「某日期、某 N 档」的全部 K 个成员，再做横截面排名。
    """
    D, K, N = M.shape
    flat = np.swapaxes(M, 1, 2).reshape(D * N, K)
    Rf = rank_rows_pct(flat)
    return np.swapaxes(Rf.reshape(D, N, K), 1, 2).astype(np.float32)


# scope(组内宇宙名) -> sector_members.json 的顶层键
_SCOPE_TO_MEMBERS_KEY = {
    "stock_industry": "industry",
    "stock_concept": "concept",
}


def _groups(scope):
    """返回 [(组名, 成员代码列表去重)]。"""
    members_map = ss.load_sector_members().get(_SCOPE_TO_MEMBERS_KEY[scope], {})
    out = []
    for nm, cds in members_map.items():
        if not cds:
            continue
        out.append((nm, list(dict.fromkeys(cds))))
    return out


# ─────────────────────────────────────────────
# 构建 / 追加
# ─────────────────────────────────────────────
def _group_path(scope, gname):
    return os.path.join(SCOPE_DIRS[scope], f"{rc._safe_name(gname)}.bin")


def _append_group_one(gname, members, new_dates, stock_data, scope):
    """把新增交易日的组内排名写回该组 .bin：成员名单不变则追加，变化则整组覆盖。"""
    R = rank_group(_members_returns_matrix(members, new_dates, stock_data))
    path = _group_path(scope, gname)
    if os.path.exists(path):
        od, om, oa = read_group_file(path)
        if list(om) == list(members):
            # 仅追加「旧文件中尚不存在」的日期（new_dates 通常都 > od[-1]）
            add_mask = ~np.isin(new_dates, od)
            nd = new_dates[add_mask]
            if nd.size:
                na = R[add_mask]
                combined_d = np.concatenate([od.astype("<i4"), nd.astype("<i4")])
                combined_a = np.concatenate([oa, na], axis=0)
                write_group_file(path, combined_d, members, combined_a)
            return
        # 成员名单变化 → 整组全量重建（覆盖旧文件）
    write_group_file(path, new_dates, members, R)


def build_grouped(scope, incremental=True, progress_cb=None):
    """计算某组内宇宙（'stock_industry' | 'stock_concept'）每日 N 日 RPS 并落盘。

    三种模式与横截面宇宙（rps_series_cache.build_universe）一致：
    - skip   : incremental 且缓存已覆盖到最新 → 秒回，不碰磁盘。
    - append : incremental 且仅新增交易日 → 只对新增日做组内排名追加，历史复用。
    - full   : 强制全量（incremental=False，或缓存列数与 N_COUNT 不符）。
    """
    if scope not in SCOPE_DIRS:
        raise ValueError(f"未知组内 universe: {scope}")
    groups = _groups(scope)
    total = len(groups)
    stock_data = _load_all_stock_returns()
    gdates = _global_calendar(stock_data)
    if gdates.size == 0:
        return {scope: 0, "days": 0, "mode": "empty"}

    meta = read_rps_meta()
    sec = meta.get(scope)
    last = sec.get("end_date") if isinstance(sec, dict) else None

    # N_LIST 列数变化（如新增 RPS1）时，旧组文件列数不符 → 强制全量重算，不允许 skip/append
    force_full = _sample_columns_mismatch(
        _group_path(scope, groups[0][0]) if groups else "",
        lambda p: read_group_file(p)[2].shape[2],
    )

    if (not force_full) and incremental and last is not None and gdates[-1] <= int(last):
        return {scope: total, "days": 0, "mode": "skip", "end_date": int(last)}

    t0 = _time.time()
    if (not force_full) and incremental and last is not None and gdates[-1] > int(last):
        new_dates = gdates[gdates > int(last)]
        for gname, members in groups:
            _append_group_one(gname, members, new_dates, stock_data, scope)
        mode = "append"
    else:
        for gname, members in groups:
            R = rank_group(_members_returns_matrix(members, gdates, stock_data))
            write_group_file(_group_path(scope, gname), gdates, members, R)
        mode = "full"
    end_date = int(gdates[-1])
    if progress_cb:
        progress_cb(scope, total, total)

    write_rps_meta_section(
        scope,
        {
            "start_date": START_DATE,
            "end_date": end_date,
            "count": total,
            "n_list": list(N_LIST),
        },
    )
    if progress_cb:
        print(
            f"  {scope}: {total} 组, {mode}, {gdates.size} 交易日, "
            f"区间 {START_DATE}~{end_date}, 耗时 {round(_time.time()-t0,1)}s",
            flush=True,
        )
    return {scope: total, "days": int(gdates.size), "mode": mode, "end_date": end_date}


def build_all_grouped(incremental=True, progress_cb=None):
    stats = {}
    for scope in SCOPE_DIRS:
        stats[scope] = build_grouped(scope, incremental=incremental, progress_cb=progress_cb)
    return stats
