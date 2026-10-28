#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""用 baostock 的 turn 字段，补齐 gbbq 没覆盖的标的的逐日流通股本。

背景
----
gbbq 只覆盖 6356 只标的，其中过滤后有股本序列的 5677 只（≈129487 条）。vipdoc 里其余
个股（次新股、北交所、老退市股…）没有股本序列，HSL 副图会整列空白。

baostock 的 `turn` 定义是 [当日成交量(股) / 当日流通股总股数(股)] × 100%，与我们的
HSL 口径完全一致（已用 sh600000 四个日期交叉验证到 6 位小数，见文档 19_ §11）。所以
可以反推：

    流通股本(股)   = volume / (turn / 100)
    流通股本(万股) = 上述 / 10000

输出 `database/capital_extra.bin`，文件格式与 `capital.bin` **完全相同**
（PackHeader 64B + 索引 16B×N + 记录 12B×M，见文档 19_ §3.3），C++ 侧会把它当
"补录包"与主包合并，主包里有的标的优先用主包。

用法
----
  python _tools/baostock_fill_capital.py --dry-run        # 只统计要补哪些标的
  python _tools/baostock_fill_capital.py --limit 5        # 先拿 5 只试跑
  python _tools/baostock_fill_capital.py                  # 全量（增量：已补的跳过）
  python _tools/baostock_fill_capital.py --force          # 强制重拉

注意
----
* 补录包里的 `total_shares_wan` 一律写 0 —— 数据源只有换手率，反推不出总股本。
  HSL 只用流通股本，将来算总市值时 0 会明显暴露"缺失"，不会静默算错。
* 反推值做 1% 相对容差的分段压缩（见 compress_steps），所以小于 1% 的股本微调
  在补录标的上会被抹平；主包（gbbq 原始记录）没有这个问题。
"""
import argparse
import datetime
import os
import struct
import time
import sys
import zlib

PACK_MAGIC = b'TDXCAP01'
PACK_VERSION = 1
HEADER_BYTES = 64
INDEX_BYTES = 16
STEP_BYTES = 12

MARKET_BY_DIR = {'sz': 0, 'sh': 1, 'bj': 2}
DIR_BY_MARKET = {0: 'sz', 1: 'sh', 2: 'bj'}

# 只补真正的个股。用白名单而不是黑名单 —— vipdoc 里混了大量可转债（11x/12x/13x）、
# 质押式回购（1318xx）、基金（15x/16x/50x/51x/52x/53x）、新三板转股（88xxxx），
# 它们要么没有 turn，要么"流通股本"是份额，补进来毫无意义。
# 实测用黑名单时 1540 个候选里只有 77 只真个股，白名单能把候选压到个位数的千位。
STOCK_PREFIXES = {
    'sh': ('600', '601', '603', '605', '688', '689', '900'),   # 900=B股
    'sz': ('000', '001', '002', '003', '300', '301', '200'),   # 200=B股
    'bj': ('430', '830', '831', '832', '833', '834', '835', '836',
           '837', '838', '839', '870', '871', '872', '873', '920'),
}

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_VIPDOC = r'C:\new_tdx64\vipdoc'
DEFAULT_DATABASE = os.path.join(ROOT, 'database')


# ============================================================
# pack 读写（与 src/CapitalStore.cpp 的二进制布局逐字节对齐）
# ============================================================
def read_pack(path):
    """返回 {(market, code): [(date, float_wan, total_wan), ...]}"""
    if not os.path.exists(path):
        return {}
    raw = open(path, 'rb').read()
    if len(raw) < HEADER_BYTES:
        print('  [warn] %s 不足 64 字节，忽略' % path)
        return {}
    (magic, version, symbol_count, record_count, gbbq_size, gbbq_mtime,
     body_crc32, index_offset, body_offset, flags) = struct.unpack('<8sIIIIQIIII', raw[:48])
    if magic != PACK_MAGIC or version != PACK_VERSION:
        print('  [warn] %s magic/version 不符，忽略' % path)
        return {}
    if index_offset != HEADER_BYTES or body_offset != HEADER_BYTES + symbol_count * INDEX_BYTES:
        print('  [warn] %s 偏移异常，忽略' % path)
        return {}
    if body_offset + record_count * STEP_BYTES != len(raw):
        print('  [warn] %s 长度不一致，忽略' % path)
        return {}
    if zlib.crc32(raw[body_offset:]) & 0xFFFFFFFF != body_crc32:
        print('  [warn] %s crc32 校验失败，忽略' % path)
        return {}

    series = {}
    for i in range(symbol_count):
        base = index_offset + i * INDEX_BYTES
        market, code_raw, _pad, first, count = struct.unpack('<B6sBII', raw[base:base + INDEX_BYTES])
        code = code_raw.decode('latin1')
        steps = []
        for k in range(count):
            off = body_offset + (first + k) * STEP_BYTES
            date, float_wan, total_wan = struct.unpack('<Iff', raw[off:off + STEP_BYTES])
            steps.append((date, float_wan, total_wan))
        series[(market, code)] = steps
    print('  读入 %s：%d 只 / %d 条' % (os.path.basename(path), symbol_count, record_count))
    return series


def write_pack(path, series):
    items = sorted(series.items())
    items = [(key, steps) for key, steps in items if steps]
    record_count = sum(len(steps) for _, steps in items)
    symbol_count = len(items)
    body_offset = HEADER_BYTES + symbol_count * INDEX_BYTES

    body = bytearray()
    index = bytearray()
    cursor = 0
    for (market, code), steps in items:
        index += struct.pack('<B6sBII', market, code.encode('latin1'), 0, cursor, len(steps))
        for date, float_wan, total_wan in steps:
            body += struct.pack('<Iff', date, float_wan, total_wan)
        cursor += len(steps)

    header = struct.pack('<8sIIIIQIIII4I',
                         PACK_MAGIC, PACK_VERSION, symbol_count, record_count,
                         0, 0,                       # 补录包不参与 gbbq 指纹判断
                         zlib.crc32(bytes(body)) & 0xFFFFFFFF,
                         HEADER_BYTES, body_offset, 0,
                         0, 0, 0, 0)
    assert len(header) == HEADER_BYTES, len(header)
    assert len(index) == symbol_count * INDEX_BYTES
    assert len(body) == record_count * STEP_BYTES

    tmp = path + '.tmp'
    with open(tmp, 'wb') as stream:
        stream.write(header)
        stream.write(index)
        stream.write(body)
    os.replace(tmp, path)
    print('  写入 %s：%d 只 / %d 条 / %d 字节'
          % (os.path.basename(path), symbol_count, record_count,
             HEADER_BYTES + len(index) + len(body)))


# ============================================================
# vipdoc 扫描
# ============================================================
def read_last_bar_day(path):
    """读 .day 最后一根 K 线的日期（YYYYMMDD）。读不出来返回 0。"""
    try:
        size = os.path.getsize(path)
        if size < 32:
            return 0
        with open(path, 'rb') as stream:
            stream.seek(size - 32)
            return struct.unpack('<5I', stream.read(20))[0]
    except OSError:
        return 0


def scan_vipdoc_candidates(vipdoc_root, known_keys):
    """返回 [(market, code, last_day)]，按最后一根 K 线日期**倒序**。

    排序理由：baostock 每只约 2~4 秒，其中退市股的查询还会吃满 socket 超时，
    405 只全量要一个多小时。按最后交易日倒序 = 还在交易的先补，退市多年的排最后。

    注意别用文件 mtime 排序 —— 通达信整份 vipdoc 的 mtime 是同一个时间戳，排不出差异。
    """
    found = []
    skipped_index = 0
    for market_dir, market in MARKET_BY_DIR.items():
        lday = os.path.join(vipdoc_root, market_dir, 'lday')
        if not os.path.isdir(lday):
            continue
        stock_prefix = STOCK_PREFIXES.get(market_dir, ())
        for name in os.listdir(lday):
            if not name.endswith('.day'):
                continue
            # vipdoc 里的文件名带市场前缀：sh/lday/sh600000.day
            code = name[:-4]
            if code.startswith(market_dir):
                code = code[len(market_dir):]
            if len(code) != 6 or not code.isdigit():
                continue
            if (market, code) in known_keys:
                continue
            if not code.startswith(stock_prefix):
                skipped_index += 1
                continue
            last_day = read_last_bar_day(os.path.join(lday, name))
            found.append((last_day, market, code))

    found.sort(key=lambda item: (-item[0], item[1], item[2]))
    return [(market, code, day) for day, market, code in found], skipped_index


# ============================================================
# baostock 取数 → 反推逐日流通股本
# ============================================================
def compress_steps(days, shares_wan, rel_tol=0.01):
    """把每天反推出来的股本压成"变化点"。

    反推值带 turn 的 6 位小数舍入噪声（turn 越小，相对噪声越大），所以用相对容差
    分段、每段取中位数；段内视为同一股本。
    """
    steps = []
    index = 0
    total = len(shares_wan)
    while index < total:
        base = shares_wan[index]
        group = []
        cursor = index
        while cursor < total and abs(shares_wan[cursor] - base) <= rel_tol * base:
            group.append(shares_wan[cursor])
            cursor += 1
        group.sort()
        value = group[len(group) // 2]
        steps.append((days[index], value))
        while cursor < total and abs(shares_wan[cursor] - value) <= rel_tol * value:
            cursor += 1
        index = cursor
    return steps


def fetch_series(bs, market, code):
    """返回 (steps, error)。steps 已是 (date, float_wan, total_wan=0) 形式。

    baostock 对"它没有的代码"（大量退市股）不返回错误码而是**直接挂住**，
    实测 sz.000023 卡了 40 s 以上还没回。所以调用方必须先把 socket 超时设小
    （见 main 里的 socket.setdefaulttimeout），并把这个函数整体包在 try 里。
    """
    bs_code = '%s.%s' % (DIR_BY_MARKET[market], code)
    rs = bs.query_history_k_data_plus(
        bs_code, 'date,volume,turn,tradestatus',
        start_date='1990-01-01',
        end_date=datetime.date.today().strftime('%Y-%m-%d'),
        frequency='d', adjustflag='3')
    if rs.error_code != '0':
        return None, 'query %s: %s' % (rs.error_code, rs.error_msg)

    days = []
    shares = []
    while rs.next():
        row = rs.get_row_data()
        day_text, volume_text, turn_text = row[0], row[1], row[2]
        if not turn_text or not volume_text:
            continue                      # 停牌：turn 为空字符串
        volume = float(volume_text)
        turn = float(turn_text)
        if volume <= 0.0 or turn <= 0.0:
            continue
        shares_stock = volume / (turn / 100.0)          # 股
        shares_wan = shares_stock / 10000.0             # 万股
        if not (10.0 <= shares_wan <= 5.0e7):           # 10 万股 ~ 5000 亿股
            continue
        try:
            stamp = int(day_text.replace('-', ''))
        except ValueError:
            continue
        days.append(stamp)
        shares.append(shares_wan)

    if len(days) < 2:
        return None, 'baostock 无有效换手率数据'

    steps = compress_steps(days, shares)
    # 头部补 pre 记录（date=0）：首根 K 线早于首个换手率日时用它兜底
    result = [(0, steps[0][1], 0.0)]
    result += [(day, value, 0.0) for day, value in steps]
    return result, None


# ============================================================
def relogin(bs):
    """重建会话。

    baostock 的客户端一旦在一次查询里撞上 socket 超时，内部接收缓冲会错位，
    之后每个查询都立刻返回 `接收数据异常，请稍后再试 / 10002007`，而且不会自愈。
    实测：一次超时之后连续 29 只全失败。所以失败后必须 logout + login。
    """
    try:
        bs.logout()
    except Exception:
        pass
    time.sleep(0.8)
    try:
        return bs.login().error_code == '0'
    except Exception:
        return False


def looks_like_network_error(error):
    if not error:
        return False
    for token in ('网络', '10002007', 'timeout', 'timed out', 'TimeoutError',
                  'ConnectionReset', 'BrokenPipe', 'codec'):
        if token in error:
            return True
    return False


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--vipdoc', default=DEFAULT_VIPDOC)
    parser.add_argument('--database', default=DEFAULT_DATABASE)
    parser.add_argument('--dry-run', action='store_true', help='只统计候选，不联网')
    parser.add_argument('--force', action='store_true', help='已补录的也重新拉')
    parser.add_argument('--limit', type=int, default=0, help='只处理前 N 只（试跑用）')
    parser.add_argument('--rel-tol', type=float, default=0.01, help='股本变化的分段相对容差')
    parser.add_argument('--timeout', type=float, default=6.0,
                        help='单次查询的 socket 超时秒数（baostock 对不存在的代码会挂住）')
    parser.add_argument('--sleep', type=float, default=0.0,
                        help='每只之间暂停秒数，避免被 baostock 限流')
    parser.add_argument('--max-fail', type=int, default=12,
                        help='连续这么多只网络失败就中止（多半是被限流，过段时间再续跑）')
    parser.add_argument('--min-last-year', type=int, default=2015,
                        help='只补最后一根 K 线在该年及以后的标的（0 = 全部，含退市老股）')
    args = parser.parse_args()

    main_pack = os.path.join(args.database, 'capital.bin')
    extra_pack = os.path.join(args.database, 'capital_extra.bin')

    print('主包 : %s' % main_pack)
    main_series = read_pack(main_pack)
    if not main_series:
        print('  [warn] 主包为空或不存在 —— 请先跑一次 kline.exe，让它从 gbbq 构建主包')

    print('补录包: %s' % extra_pack)
    extra_series = read_pack(extra_pack)
    # 早期版本用黑名单筛候选，混进了可转债/回购/基金，这里顺手清掉
    kept = {key: steps for key, steps in extra_series.items()
            if key[1].startswith(STOCK_PREFIXES.get(DIR_BY_MARKET.get(key[0], ''), ()))}
    if len(kept) != len(extra_series):
        print('  剔除补录包里非个股的 %d 条' % (len(extra_series) - len(kept)))
        extra_series = kept

    candidates, skipped_index = scan_vipdoc_candidates(args.vipdoc, set(main_series))
    print('\nvipdoc 里主包未覆盖的个股候选：%d 只（已跳过指数/ETF %d 个）'
          % (len(candidates), skipped_index))

    if args.min_last_year > 0:
        before = len(candidates)
        candidates = [item for item in candidates
                      if item[2] >= args.min_last_year * 10000]
        print('  只看最后交易日 >= %d 年的：%d 只（略过退市/停牌 %d 只，--min-last-year 0 可全做）'
              % (args.min_last_year, len(candidates), before - len(candidates)))

    # 北交所 baostock 明确不支持（实测 bj.430047 返回 10004011），直接不做，
    # 否则每只都要白等一个 socket 超时。
    bj_count = sum(1 for market, _code, _day in candidates if market == 2)
    if bj_count:
        candidates = [item for item in candidates if item[0] != 2]
        print('  跳过北交所 %d 只（baostock 不覆盖）' % bj_count)

    candidates = [(market, code) for market, code, _day in candidates]
    todo = [item for item in candidates
            if args.force or item not in extra_series]
    print('本次待补：%d 只（补录包已有 %d 只）' % (len(todo), len(extra_series)))
    if args.dry_run:
        for market, code in todo[:20]:
            print('  %s%s' % (DIR_BY_MARKET[market], code))
        if len(todo) > 20:
            print('  ...（共 %d 只）' % len(todo))
        return 0

    if not todo:
        print('没有需要补的标的。')
        return 0
    if args.limit > 0:
        todo = todo[:args.limit]

    try:
        import baostock as bs
    except ImportError:
        print('未安装 baostock。本机可用：\n'
              '  C:\\Users\\Administrator\\miniconda3\\envs\\kline\\python.exe %s' % __file__)
        return 1

    # 必须设 socket 超时：baostock 遇到它没有的代码会一直挂住（既不返回也不报错），
    # 不设的话整个脚本会卡在第一只退市股上，实测 sz.000023 超过 40 s 不返回。
    import socket
    socket.setdefaulttimeout(args.timeout)

    login = bs.login()
    if login.error_code != '0':
        print('baostock 登录失败：%s %s' % (login.error_code, login.error_msg))
        return 1

    added = 0
    failed = []
    consecutive_network_fail = 0
    aborted = False
    try:
        for order, (market, code) in enumerate(todo, 1):
            symbol = '%s%s' % (DIR_BY_MARKET[market], code)
            if args.sleep > 0:
                time.sleep(args.sleep)
            error_text = None
            try:
                steps, error = fetch_series(bs, market, code)
                if steps is None:
                    error_text = error
            except Exception as exc:                  # 超时 / 连接被重置
                error_text = '%s: %s' % (type(exc).__name__, exc)

            if error_text is not None:
                failed.append((symbol, error_text))
                network = looks_like_network_error(error_text)
                consecutive_network_fail = (consecutive_network_fail + 1) if network else 0
                print('  [%d/%d] %s 跳过：%s' % (order, len(todo), symbol, error_text))
                if network:
                    relogin(bs)                       # 会话已被弄坏，必须重建
                if consecutive_network_fail >= args.max_fail:
                    print('  ** 连续 %d 只网络失败，判定被限流，中止。'
                          '已保存的进度不会丢，过一段时间再跑一次即可续上 **'
                          % consecutive_network_fail)
                    aborted = True
                    break
                continue

            consecutive_network_fail = 0
            extra_series[(market, code)] = steps
            added += 1
            if order % 20 == 0 or order == len(todo):
                print('  [%d/%d] %s  %d 个变化点（累计成功 %d）'
                      % (order, len(todo), symbol, len(steps), added))
            if added % 50 == 0:
                write_pack(extra_pack, extra_series)   # 分段落盘，中断不丢进度
                print('  --- 已落盘 %d 只 ---' % len(extra_series))
    finally:
        try:
            bs.logout()
        except Exception:
            pass

    if added:
        write_pack(extra_pack, extra_series)

    print('\n完成：成功 %d 只，失败/跳过 %d 只%s'
          % (added, len(failed), '（因限流提前中止）' if aborted else ''))
    for symbol, error in failed[:10]:
        print('  %s  %s' % (symbol, error))
    return 0


if __name__ == '__main__':
    sys.exit(main())
