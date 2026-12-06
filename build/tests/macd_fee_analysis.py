#!/usr/bin/env python
# -*- coding: utf-8 -*-
# macd_fee_analysis.py —— 独立 Python 复现（正确 A 股口径）：
#   指标=后复权 MACD；成交/估值=不复权真实价；本金 10 万；整数手；除权按复权因子调持股数。
#   与 C++ test_macd_strategy 交叉验证。
import struct, json, math, bisect, sys

CODE = sys.argv[1] if len(sys.argv) > 1 else "sh600000"
DAY  = sys.argv[2] if len(sys.argv) > 2 else r"C:\new_tdx64\vipdoc\sh\lday\sh600000.day"
ADJ  = sys.argv[3] if len(sys.argv) > 3 else r"database\adjust_factors.json"
CAP, LOT = 100_000.0, 100
BUY_R, SELL_R, MIN_C = 0.00026, 0.00126, 5.0

data = open(DAY, "rb").read(); n = len(data)//32; rows = []
for i in range(n):
    dt,o,h,l,c,a,v,r = struct.unpack_from("<IIIIIfII", data, i*32)
    rows.append((dt, o/100., h/100., l/100., c/100.))
rows.sort()
fac = json.load(open(ADJ, encoding="utf-8"))["stocks"][CODE]["factors"]
fd = [int(x["date"].replace("-","")) for x in fac]; fb = [float(x["back"]) for x in fac]
def back_at(t):
    i = bisect.bisect_right(fd, t)-1; return fb[i] if i>=0 else 1.0

raw   = [(dt,o,h,l,c) for dt,o,h,l,c in rows]              # 不复权（成交/估值）
factor= [back_at(dt) for dt,_,_,_,_ in rows]               # 后复权累计因子
adj_c = [c*factor[i] for i,(_,_,_,_,c) in enumerate(rows)] # 后复权收盘（算指标）
N = len(raw)

kf,ks,kd = 2/13,2/27,2/10; ef=es=adj_c[0]; dea=0.0; dif=[]; deas=[]
for i in range(N):
    px=adj_c[i]
    if i>0: ef=px*kf+ef*(1-kf); es=px*ks+es*(1-ks)
    v=ef-es; dea=v*kd+dea*(1-kd); dif.append(v); deas.append(dea)

sig={}
for i in range(1,N):
    if dif[i-1]<=deas[i-1] and dif[i]>deas[i]:  sig[i+1]=1.0
    if dif[i-1]>=deas[i-1] and dif[i]<deas[i]:  sig[i+1]=0.0
execs={k:v for k,v in sig.items() if k<=N-1}

cash, shares, peak, prev_nav = CAP, 0.0, 1.0, 1.0
total_fee=0.0; buy_notional=0.0; sell_notional=0.0; legs=0; navs=[]
rt_open=False; entry_index=-1; entry_price=0.; entry_shares=0.; entry_cost=0.; rt_short=False
trades=[]
for t in range(N):
    dt,o,h,l,c = raw[t]
    if t>0 and factor[t-1]>0: shares *= factor[t]/factor[t-1]     # 除权调持股
    if t in execs:
        target=execs[t]; eq_open=cash+shares*o
        if target>=0: tgt_sh=math.floor(target*eq_open/(o*LOT))*LOT
        else:         tgt_sh=-math.floor(-target*eq_open/(o*LOT))*LOT
        d0=tgt_sh-shares
        if d0>0:
            max_add=math.floor(cash/(o*(1+BUY_R)*LOT))*LOT
            if d0>max_add: tgt_sh=shares+max(0.0,max_add)
        delta=tgt_sh-shares
        if abs(delta)*o>1.0:
            legs+=1; notional=abs(delta)*o; sell_side=delta<0
            if delta>0: buy_notional+=notional
            else:       sell_notional+=notional
            fee=max(notional*(SELL_R if sell_side else BUY_R), MIN_C); total_fee+=fee
            was=abs(shares)>1e-9; now=abs(tgt_sh)>1e-9; flip=was and now and (shares>0)!=(tgt_sh>0)
            cm=abs(shares) if was else 0.; om=abs(tgt_sh) if now else 0.; ms=cm+om
            fee_close=fee*cm/ms if ms>0 else fee; fee_open=fee*om/ms if ms>0 else 0.
            if rt_open and (not now or flip):
                ex=abs(shares)
                if not rt_short:
                    pnl=(ex*o-fee_close)-entry_cost
                    gross=(ex*o-entry_shares*entry_price)/(entry_shares*entry_price)
                else:
                    pnl=entry_cost-(ex*o+fee_close)
                    gross=(entry_shares*entry_price-ex*o)/(entry_shares*entry_price)
                trades.append(dict(net=pnl/entry_cost if entry_cost>0 else 0, is_win=pnl>0, is_short=rt_short))
                rt_open=False
            if now and not rt_open:
                rt_open=True; entry_index=t; entry_price=o; entry_shares=abs(tgt_sh); rt_short=tgt_sh<0
                entry_cost=entry_shares*o-fee_open if rt_short else entry_shares*o+fee_open
            cash-=delta*o+fee; shares=tgt_sh
    eq=cash+shares*c; nav=eq/CAP; peak=max(peak,nav); navs.append((nav,(peak-nav)/peak))

terminal=navs[-1][0]; mdd=max(d for _,d in navs)
rets=[navs[i][0]/navs[i-1][0]-1 for i in range(1,N)]; M=len(rets)
mean=sum(rets)/M; var=sum((r-mean)**2 for r in rets)/(M-1); sd=math.sqrt(var)
sharpe=(mean*252)/(sd*math.sqrt(252)) if sd>0 else float('nan')
nt=len(trades); wins=sum(1 for x in trades if x["is_win"])
print(f"[PY] {CODE} bars={N} 本金={CAP:.0f} 整数手={LOT}")
print(f"[PY] 回合={nt} 单边腿={legs} 胜率={wins/nt:.4f}")
print(f"[PY] 期末净值={terminal:.4f} 终值={terminal*CAP:.2f}元 年化={(terminal**(252/M)-1):.4f}")
print(f"[PY] 夏普={sharpe:.4f} 年化波动={sd*math.sqrt(252):.4f} 最大回撤={mdd:.4f}")
print(f"[PY] 手续费={total_fee:.2f}元 (占本金{total_fee/CAP*100:.1f}%) 买名义={buy_notional*CAP:.0f} 卖名义={sell_notional*CAP:.0f}")
