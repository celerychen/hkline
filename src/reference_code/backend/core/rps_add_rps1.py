"""把 RPS1（1 日收益横截面排名 ×100）补进已有缓存——只插列、不重建。

背景：此前 RPS 缓存只有 9 档 [3,5,10,20,30,60,100,120,240]。RPS1 = 当日涨幅排名，
即 1 日收益的横截面百分位 ×100，置于最前（列 0），变成 10 档
[1,3,5,10,20,30,60,100,120,240]。

为什么只插列、不重建：
- 原有 9 列 RPS / 收益已经是算好且正确的，重算既浪费又有改动风险。
- RPS1 只依赖各标的「1 日收益」，直接从源收盘价算即可，无需重算其它 9 档。
- 唯一不可避免的成本：每标的需读一次源 .day 取收盘价算 1 日收益（这是 RPS1 数据的本质成本，
  与"全量重建"的 .day 读取阶段相同，但省掉了 9 档收益 + 9 档 RPS 的重算与重写）。

覆盖 5 套宇宙：
- return_cache：个股(hfq) / 行业指数 / 概念指数 —— 补 N=1 列（前插），便于日后增量追加当日 RPS1。
- rps_daily 横截面：stock / industry_index / concept_index —— 前插 RPS1 列。
- rps_grouped 组内：stock_industry / stock_concept —— 组内前插 RPS1 列。

排名口径与既有 9 档完全一致：pd.DataFrame(...).rank(axis=1, pct=True, method="average")*100，
NaN 保留（当日无数据的标的自动剔除、不参与分母）。

用法：
    python -m backend.core.rps_add_rps1
"""

import os
import sys
import time

import numpy as np
import pandas as pd

sys.path.insert(
    0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
)

from backend.core import tdx_source
from backend.core import return_cache as rc
from backend.core import rps_rank
from backend.core import rps_series_cache as m
from backend.core import rps_grouped_cache as gc


def _load_ret1(code: str, is_index: bool):
    """取单标的 1 日收益序列 (dates:int64[n], ret1:float64[n])，首日 ret1=NaN。

    stock 用后复权收盘价（与 return_cache 个股口径一致，全量 limit=None）；
    指数用不复权（88x .day，由行业/概念中文名反查 tdx 代码）。
    若源无数据返回 None。
    """
    root = rc.get_config().get("vipdoc_root")
    if not root or not os.path.exists(root):
        return None
    try:
        if is_index:
            tdx_code = _INDEX_CODE_BY_SAFE.get(code)
            if not tdx_code:
                return None
            df = tdx_source.parse_day_file(tdx_code, root)
            if df is None or df.empty or len(df) < 2 or "close" not in df.columns:
                return None
            closes = df["close"].values.astype(np.float64)
            dates = rc._dates_from_series(df.index)
        else:
            closes, dates = rc._stock_closes_dates(code, root)
            if closes is None or len(closes) < 2:
                return None
    except Exception:
        return None
    s = pd.Series(closes)
    ret1 = (s / s.shift(1) - 1.0).values.astype(np.float64)
    return dates, ret1


def _insert_return_cache(scope_name, d, is_index, rets, progress_cb=None):
    """return_cache：把 ret1 前插为列 0（9 档→10 档，含 N=1）。已 10 列的跳过。"""
    files = [f for f in os.listdir(d) if f.endswith(".bin")] if os.path.isdir(d) else []
    total = len(files)
    done = 0
    for f in files:
        path = os.path.join(d, f)
        code = f[:-4]
        try:
            old_d, old_arr, _ = rc.read_entity_file(path)
        except Exception:
            done += 1
            continue
        if old_arr.shape[1] >= rc.N_COUNT:
            done += 1
            continue
        res = rets.get(code) or _load_ret1(code, is_index)
        if res is None:
            done += 1
            continue
        cdates, cret1 = res
        rmap = dict(zip(cdates.tolist(), cret1.tolist()))
        col0 = np.array(
            [rmap.get(int(dt), np.nan) for dt in old_d], dtype=np.float64
        )
        new_arr = np.column_stack([col0, old_arr.astype(np.float64)])
        try:
            rc.write_entity_file(path, old_d, new_arr)
        except Exception:
            pass
        done += 1
        if progress_cb and (done % 500 == 0 or done == total):
            progress_cb(scope_name, done, total)
    return done


def _insert_rps_cross(universe, rps_dir, is_index, rets, progress_cb=None):
    """rps_daily 横截面：算 RPS1 横截面，前插到各标的 9 列 RPS 之前。已 10 列的跳过。"""
    files = (
        [f for f in os.listdir(rps_dir) if f.endswith(".bin")]
        if os.path.isdir(rps_dir)
        else []
    )
    # 加载本宇宙全部标的 ret1
    local = {}
    for f in files:
        code = f[:-4]
        r = rets.get(code) or _load_ret1(code, is_index)
        if r is not None:
            local[code] = r
    if not local:
        return 0
    # 日期并集
    all_dates = sorted(set().union(*[set(d.tolist()) for d, _ in local.values()]))
    di = {d: i for i, d in enumerate(all_dates)}
    codes = list(local.keys())
    mat = np.full((len(all_dates), len(codes)), np.nan, dtype=np.float64)
    for j, code in enumerate(codes):
        dts, r = local[code]
        for k, dt in enumerate(dts.tolist()):
            mat[di[dt], j] = r[k]
    rps1_mat = rps_rank.rank_rows_pct(mat)  # (len(all_dates), n_entities)
    rps1_by_code = {code: rps1_mat[:, j] for j, code in enumerate(codes)}

    total = len(files)
    done = 0
    for f in files:
        code = f[:-4]
        path = os.path.join(rps_dir, f)
        try:
            old_d, old_arr, _ = m.read_rps_file(path)
        except Exception:
            done += 1
            continue
        if old_arr.shape[1] >= m.N_COUNT:
            done += 1
            continue
        r1 = rps1_by_code.get(code)
        if r1 is None:
            done += 1
            continue
        rmap = dict(zip(all_dates, r1.tolist()))
        col0 = np.array([rmap.get(int(dt), np.nan) for dt in old_d], dtype=np.float64)
        new_arr = np.column_stack([col0, old_arr.astype(np.float64)])
        try:
            m.write_rps_file(path, old_d, new_arr)
        except Exception:
            pass
        done += 1
        if progress_cb and (done % 500 == 0 or done == total):
            progress_cb(universe, done, total)
    return done


def _insert_rps_grouped(scope, progress_cb=None):
    """rps_grouped 组内：组内前插 RPS1 列。成员为个股，复用 stock ret1（调用方传入共享缓存）。"""
    d = gc.SCOPE_DIRS[scope]
    files = [f for f in os.listdir(d) if f.endswith(".bin")] if os.path.isdir(d) else []
    total = len(files)
    done = 0
    for f in files:
        path = os.path.join(d, f)
        try:
            gd, members, old = gc.read_group_file(path)
        except Exception:
            done += 1
            continue
        if old.shape[2] >= m.N_COUNT:
            done += 1
            continue
        K = len(members)
        D = len(gd)
        mat = np.full((D, K), np.nan, dtype=np.float64)
        for k, code in enumerate(members):
            res = _STOCK_RET1.get(code)
            if res is None:
                res = _load_ret1(code, False)
                if res is not None:
                    _STOCK_RET1[code] = res
            if res is None:
                continue
            dts, r = res
            rmap = dict(zip(dts.tolist(), r.tolist()))
            for i, dt in enumerate(gd.tolist()):
                mat[i, k] = rmap.get(int(dt), np.nan)
        # 组内排名（每日期沿成员维），复用既有排名口径
        rps1 = gc.rank_group(mat[:, :, None])[:, :, 0]  # (D, K)
        new = np.concatenate([rps1[:, :, None], old.astype(np.float64)], axis=2)
        try:
            gc.write_group_file(path, gd, members, new)
        except Exception:
            pass
        done += 1
        if progress_cb and (done % 50 == 0 or done == total):
            progress_cb(scope, done, total)
    return done


# 跨调用共享的个股 1 日收益缓存（stock 横截面 + 组内成员复用，避免重复读 .day）
_STOCK_RET1 = {}

# 指数缓存文件名是「行业/概念中文名」经 _safe_name 处理，需反查回 tdx 代码才能读 88x .day
try:
    from backend.core import sector_source as _ss

    _INDEX_CODE_BY_SAFE = {}
    for _scope in ("industry", "concept"):
        for _name, _code in _ss.sector_index_codes().get(_scope, []):
            _INDEX_CODE_BY_SAFE[rc._safe_name(_name)] = _code
except Exception:
    _INDEX_CODE_BY_SAFE = {}


def migrate_add_rps1(progress_cb=None):
    """执行全部 5 套宇宙的 RPS1 列插入。返回统计 dict。"""
    t0 = time.time()
    stats = {}

    # 1) 个股：return_cache + rps 横截面（先加载 stock ret1 供后续组内复用）
    stock_ret_cache = os.path.join(rc.STOCK_DIR)
    stock_rps_dir = m.STOCK_RPS_DIR
    stock_files = (
        [f for f in os.listdir(stock_rps_dir) if f.endswith(".bin")]
        if os.path.isdir(stock_rps_dir)
        else []
    )
    for f in stock_files:
        code = f[:-4]
        r = _load_ret1(code, False)
        if r is not None:
            _STOCK_RET1[code] = r
    stats["return_cache_stock"] = _insert_return_cache(
        "return_cache_stock", stock_ret_cache, False, _STOCK_RET1, progress_cb
    )
    stats["stock"] = _insert_rps_cross(
        "stock", stock_rps_dir, False, _STOCK_RET1, progress_cb
    )

    # 2) 行业指数 / 概念指数：return_cache + rps 横截面
    ind_ret = os.path.join(rc.IND_DIR)
    con_ret = os.path.join(rc.CONCEPT_DIR)
    ind_rps = m.IND_RPS_DIR
    con_rps = m.CONCEPT_RPS_DIR
    stats["return_cache_industry"] = _insert_return_cache(
        "return_cache_industry", ind_ret, True, {}, progress_cb
    )
    stats["return_cache_concept"] = _insert_return_cache(
        "return_cache_concept", con_ret, True, {}, progress_cb
    )
    stats["industry_index"] = _insert_rps_cross(
        "industry_index", ind_rps, True, {}, progress_cb
    )
    stats["concept_index"] = _insert_rps_cross(
        "concept_index", con_rps, True, {}, progress_cb
    )

    # 3) 组内：stock_industry / stock_concept（复用 _STOCK_RET1）
    stats["stock_industry"] = _insert_rps_grouped("stock_industry", progress_cb)
    stats["stock_concept"] = _insert_rps_grouped("stock_concept", progress_cb)

    # 4) 刷新中央元数据（n_list 现在含 1）
    try:
        from backend.core.build_rps_series import _rebuild_meta

        meta = _rebuild_meta()
        stats["meta"] = meta
    except Exception as e:
        stats["meta_error"] = str(e)

    stats["elapsed_s"] = round(time.time() - t0, 1)
    return stats


if __name__ == "__main__":
    pcb = lambda s, d, tot: print(f"  {s}: {d}/{tot}", flush=True)
    print("开始把 RPS1 插入已有缓存（只插列、不重建）...", flush=True)
    stats = migrate_add_rps1(progress_cb=pcb)
    print("完成:", stats, flush=True)
