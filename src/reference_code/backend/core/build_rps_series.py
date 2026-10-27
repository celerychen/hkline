"""离线构建 RPS 时间序列缓存（个股 / 行业指数 / 概念指数 横截面 + 行业内/概念内个股 组内）。

用法：
    python -m backend.core.build_rps_series                        # 增量：构建全部 5 套（已覆盖则秒回）
    python -m backend.core.build_rps_series --full                  # 强制全量重建全部 5 套
    python -m backend.core.build_rps_series --universe stock        # 只算单个横截面宇宙
    python -m backend.core.build_rps_series --universe stock_industry  # 只算单个组内宇宙
    python -m backend.core.build_rps_series --refresh               # 拉取最新收益后追加今日 RPS（界面"当日实时算"的落点）
    python -m backend.core.build_rps_series --add-rps1              # 仅把 RPS1 列(1日收益排名)插入已有缓存，不重建
                                                                   #   （见 backend.core.rps_add_rps1.migrate_add_rps1）

依赖：return_cache 已按当前 N_LIST 构建完成（个股后复权、指数不复权）。
refresh：先 return_cache 增量（含今日个股/指数收益），再对 5 套 RPS 各按新增日追加。
"""

import os
import sys
import time

sys.path.insert(
    0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
)

from backend.core import return_cache as rc
from backend.core import rps_series_cache as m
from backend.core import rps_grouped_cache as gc


def _rebuild_meta():
    """扫描 5 套 RPS 目录，统一刷新中央 _meta.json（含每套起止日期）。"""
    meta = {}
    # 三套横截面宇宙
    for section, (src_dir, rps_dir) in m.UNIVERSES.items():
        files = [f for f in os.listdir(rps_dir) if f.endswith(".bin")] if os.path.isdir(rps_dir) else []
        if not files:
            continue
        starts, ends = [], []
        for f in files:
            d, _, _ = m.read_rps_file(os.path.join(rps_dir, f))
            starts.append(int(d[0]))
            ends.append(int(d[-1]))
        meta[section] = {
            "start_date": min(starts),
            "end_date": max(ends),
            "count": len(files),
            "n_list": list(m.N_LIST),
        }
    # 两套组内宇宙
    for section, d in gc.SCOPE_DIRS.items():
        files = [f for f in os.listdir(d) if f.endswith(".bin")] if os.path.isdir(d) else []
        if not files:
            continue
        starts, ends = [], []
        for f in files:
            dd, _, _ = gc.read_group_file(os.path.join(d, f))
            starts.append(int(dd[0]))
            ends.append(int(dd[-1]))
        meta[section] = {
            "start_date": min(starts),
            "end_date": max(ends),
            "count": len(files),
            "n_list": list(m.N_LIST),
        }
    m.write_rps_meta(meta)
    return meta


def refresh_all_rps():
    """拉取最新收益（return_cache 增量）后，把新增交易日追加到全部 5 套 RPS 缓存。"""
    # 1) 收益层：增量刷新个股 / 行业 / 概念指数（含今日，如 vipdoc 已更新）
    rc.build_all(incremental=True)
    # 2) 三套横截面宇宙：仅新增日追加
    m.build_all(incremental=True)
    # 3) 两套组内宇宙：仅新增日追加
    gc.build_all_grouped(incremental=True)
    # 4) 全市场上涨得分比例（复用 return_cache 后复权 ret1；失败不阻断 RPS 刷新）
    try:
        from backend.core import market_upscore as mu

        mu_stat = mu.build_market_upscore(incremental=True)
        print("  market_upscore:", mu_stat, flush=True)
    except Exception as e:
        print("  market_upscore 刷新失败(不影响RPS):", e, flush=True)
    # 5) 刷新中央元数据（起止日期）
    return _rebuild_meta()


if __name__ == "__main__":
    t = time.time()
    incremental = "--full" not in sys.argv
    universes = None
    if "--universe" in sys.argv:
        i = sys.argv.index("--universe")
        if i + 1 < len(sys.argv):
            universes = [sys.argv[i + 1]]

    pcb = lambda s, d, tot: print(f"  {s}: {d}/{tot}", flush=True)

    if "--add-rps1" in sys.argv:
        from backend.core.rps_add_rps1 import migrate_add_rps1

        stats = migrate_add_rps1(progress_cb=pcb)
        print("RPS1 插入完成:", stats)
    elif "--refresh" in sys.argv:
        meta = refresh_all_rps()
        print("refresh 完成, 元数据:", meta)
    else:
        if not universes:
            stats = {}
            stats.update(m.build_all(progress_cb=pcb, incremental=incremental))
            stats.update(gc.build_all_grouped(progress_cb=pcb, incremental=incremental))
            _rebuild_meta()
        else:
            u = universes[0]
            if u in gc.SCOPE_DIRS:
                stats = {
                    u: gc.build_grouped(u, incremental=incremental, progress_cb=pcb)
                }
            else:
                stats = m.build_all(
                    progress_cb=pcb, incremental=incremental, universes=[u]
                )
        print(
            "完成:",
            stats,
            "模式=",
            "增量" if incremental else "全量",
            "耗时",
            round(time.time() - t, 1),
            "s",
        )
