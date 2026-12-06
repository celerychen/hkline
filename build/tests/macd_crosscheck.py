#!/usr/bin/env python
# -*- coding: utf-8 -*-
# macd_crosscheck.py —— 用完全独立的 Python 复现同一策略与同一记账口径，交叉验证 C++ backtest 引擎。
# 数据：直接解析 sh600000 .day（32字节定长）→ 后复权(back) → MACD(adjust=False,12/26/9)
#       → 金叉Buy/死叉Sell → 次根开盘成交 → A股费率 → 归一 shares 记账（与 C++ Run 逐行对齐）。
import struct, json, math, bisect, sys

CODE = sys.argv[1] if len(sys.argv) > 1 else "sh600000"
DAY  = sys.argv[2] if len(sys.argv) > 2 else r"C:\new_tdx64\vipdoc\sh\lday\sh600000.day"
ADJ  = sys.argv[3] if len(sys.argv) > 3 else r"database\adjust_factors.json"

# ---- 1) 解析 .day：date,open,high,low,close 均 uint32(分)，amount float32，volume/reserved uint32
def read_day(path):
    with open(path, "rb") as f:
        data = f.read()
    n = len(data) // 32
    rows = []
    for i in range(n):
        date, o, h, l, c, amount, vol, resv = struct.unpack_from("<IIIIIfII", data, i * 32)
        rows.append((date, o / 100.0, h / 100.0, l / 100.0, c / 100.0))
    rows.sort(key=lambda r: r[0])
    return rows

# ---- 2) 后复权：back 累计因子，idx = 最后一个 fdate<=bar_date
d = json.load(open(ADJ, encoding="utf-8"))
factors = d["stocks"][CODE]["factors"]
fdates = [int(x["date"].replace("-", "")) for x in factors]
fbacks = [float(x["back"]) for x in factors]
def back_at(date):
    i = bisect.bisect_right(fdates, date) - 1
    return fbacks[i] if i >= 0 else 1.0

rows = read_day(DAY)
bars = []
for (date, o, h, l, c) in rows:
    bf = back_at(date)
    bars.append((date, o * bf, h * bf, l * bf, c * bf))
n = len(bars)
closes = [b[4] for b in bars]

# ---- 3) MACD(12,26,9)，adjust=False，与 Indicator.cpp CalcMACD 完全一致
kf, ks, kd = 2/13, 2/27, 2/10
ef = es = closes[0]; dea = 0.0
dif, deas = [], []
for i, px in enumerate(closes):
    if i > 0:
        ef = px*kf + ef*(1-kf); es = px*ks + es*(1-ks)
    dv = ef - es
    dea = dv*kd + dea*(1-kd)
    dif.append(dv); deas.append(dea)

# ---- 4) 金叉/死叉 → 信号（确认位 i，成交 i+1）
sig = {}  # exec_index -> target weight（同 exec 取最后）
for i in range(1, n):
    up   = dif[i-1] <= deas[i-1] and dif[i] > deas[i]
    down = dif[i-1] >= deas[i-1] and dif[i] < deas[i]
    if up:   sig[i+1] = 1.0
    if down: sig[i+1] = 0.0
execs = {k: v for k, v in sig.items() if k <= n-1}

# ---- 5) 归一 shares 记账（逐行对齐 C++ Run）
CAP = 1_000_000.0
BUY_RATE, SELL_RATE, MIN_COMM_NORM = 0.00026, 0.00126, 5.0/CAP
cash, shares, total_fee, peak, prev_nav = 1.0, 0.0, 0.0, 1.0, 1.0
rt_open=False; entry_index=-1; p_entry=0.0; w_entry=0.0; entry_fee_norm=0.0
trades=[]; navs=[]
for t in range(n):
    date, o, h, l, c = bars[t]
    exec_px = o
    if t in execs:
        target = execs[t]
        nav_open = cash + shares*exec_px
        shares_new = target*nav_open/exec_px if exec_px > 0 else shares
        dshares = shares_new - shares
        notional = abs(dshares)*exec_px
        if notional > 1e-12:
            sell_side = dshares < 0
            fee = notional*(SELL_RATE if sell_side else BUY_RATE)
            fee = max(fee, MIN_COMM_NORM)
            total_fee += fee*CAP
            w_prev = shares*exec_px/nav_open if nav_open > 0 else 0.0
            was_pos = abs(w_prev) > 1e-12; now_pos = abs(target) > 1e-12
            flip = was_pos and now_pos and ((w_prev > 0) != (target > 0))
            close_mag = abs(w_prev) if was_pos else 0.0
            open_mag  = abs(target) if now_pos else 0.0
            ms = close_mag + open_mag
            fee_close = fee*close_mag/ms if ms > 0 else 0.0
            fee_open  = fee*open_mag/ms  if ms > 0 else 0.0
            if rt_open and (abs(target) < 1e-12 or flip):
                dirv = 1 if w_entry > 0 else -1
                gross = dirv*(exec_px/p_entry - 1.0)
                rtn = abs(w_entry)
                net = gross - (entry_fee_norm+fee_close)/rtn if rtn > 0 else gross
                trades.append(dict(ei=entry_index, xi=t, ep=p_entry, xp=exec_px,
                                   gross=gross, net=net, is_short=(w_entry<0), is_win=(net>0)))
                rt_open=False
            if now_pos and not rt_open:
                rt_open=True; entry_index=t; p_entry=exec_px; w_entry=target; entry_fee_norm=fee_open
            cash = nav_open - shares_new*exec_px - fee
            shares = shares_new
    nav = cash + shares*c
    if nav > peak: peak = nav
    dd = (peak-nav)/peak if peak > 0 else 0.0
    navs.append((nav, dd))
if rt_open:
    dirv = 1 if w_entry > 0 else -1
    gross = dirv*(bars[n-1][4]/p_entry - 1.0)
    rtn = abs(w_entry)
    net = gross - entry_fee_norm/rtn if rtn > 0 else gross
    trades.append(dict(ei=entry_index, xi=n-1, ep=p_entry, xp=bars[n-1][4],
                       gross=gross, net=net, is_short=(w_entry<0), is_win=(net>0)))

# ---- 6) 绩效
terminal_nav = navs[-1][0]
max_dd = max(dd for _, dd in navs)
rets = [navs[t][0]/navs[t-1][0]-1.0 for t in range(1, n)]
N = len(rets)
mean = sum(rets)/N
var = sum((r-mean)**2 for r in rets)/(N-1)
sd = math.sqrt(var)
sharpe = (mean*252)/(sd*math.sqrt(252)) if sd > 0 else float("nan")
ann = terminal_nav**(252.0/N) - 1.0 if terminal_nav > 0 else float("nan")
n_trades = len(trades)
wins = sum(1 for tr in trades if tr["is_win"])
win_rate = wins/n_trades if n_trades else float("nan")

print(f"[PY] code={CODE} bars={n} first={bars[0][0]} last={bars[-1][0]} "
      f"close0={bars[0][4]:.3f} closeN={bars[-1][4]:.3f}")
print(f"[PY] n_trades={n_trades} win_rate={win_rate:.4f} (胜{wins} 负{n_trades-wins})")
print(f"[PY] terminal_nav={terminal_nav:.4f} total_return={terminal_nav-1:.4f} annual_return={ann:.4f}")
print(f"[PY] sharpe={sharpe:.4f} annual_vol={sd*math.sqrt(252):.4f} max_drawdown={max_dd:.4f}")
print(f"[PY] total_fee={total_fee:.2f}")
