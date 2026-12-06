import struct, json, bisect, math
CAP, LOT = 1e5, 100
BR, SR, MC = 0.00026, 0.00126, 5.0
data = open(r'C:\new_tdx64\vipdoc\sh\lday\sh600000.day','rb').read(); n=len(data)//32; rows=[]
for i in range(n):
    dt,o,h,l,c,a,v,r = struct.unpack_from('<IIIIIfII',data,i*32); rows.append((dt,o/100.,h/100.,l/100.,c/100.))
rows.sort()
fac = json.load(open('database/adjust_factors.json',encoding='utf-8'))['stocks']['sh600000']['factors']
fd=[int(x['date'].replace('-','')) for x in fac]; fb=[float(x['back']) for x in fac]
def bk(t):
    i=bisect.bisect_right(fd,t)-1; return fb[i] if i>=0 else 1.
raw=rows; N=len(raw); back=[bk(dt) for dt,*_ in rows]
adjc=[c*back[i] for i,(_,_,_,_,c) in enumerate(rows)]
# MACD 后复权
kf,ks,kd=2/13,2/27,2/10; ef=es=adjc[0]; dea=0.; dif=[]; deas=[]
for i in range(N):
    px=adjc[i]
    if i>0: ef=px*kf+ef*(1-kf); es=px*ks+es*(1-ks)
    v=ef-es; dea=v*kd+dea*(1-kd); dif.append(v); deas.append(dea)
# MA60 后复权
ma60=[None]*N; s=0.
for i in range(N):
    s+=adjc[i]
    if i>=60: s-=adjc[i-60]
    if i>=59: ma60[i]=s/60
# 权重数组
w=[0.5]*N
for i in range(1,N):
    bull = dif[i]>deas[i]
    up = ma60[i] is not None and ma60[i-1] is not None and ma60[i]>ma60[i-1]
    w[i]=1.0 if (bull and up) else 0.5
# 构造 execs：仅当 w 变化才 (i+1, w[i])（与 C++ RunWeights 一致）
execs=[]; prev=0.0
for i in range(N):
    wi=w[i]
    if abs(wi-prev)<1e-12: continue
    ex=i+1
    if ex>N-1: continue
    execs.append((ex,wi)); prev=wi
execmap=dict(execs)
# 撮合：不复权+因子，整数手，现金约束
cash,shares=CAP,0.0; tf=0.0
for t in range(N):
    dt,o,h,l,c=raw[t]
    if t>0 and back[t-1]>0: shares*=back[t]/back[t-1]
    if t in execmap:
        tg=execmap[t]; eq=cash+shares*o
        ts=math.floor(tg*eq/(o*LOT))*LOT
        d0=ts-shares
        if d0>0:
            ma=math.floor(cash/(o*(1+BR)*LOT))*LOT
            if d0>ma: ts=shares+max(0.,ma)
        delta=ts-shares
        if abs(delta)*o>1.:
            fee=max(abs(delta)*o*(SR if delta<0 else BR),MC); tf+=fee
            cash-=delta*o+fee; shares=ts
term=(cash+shares*raw[-1][4])/CAP
print('PY(变化才调仓) 期末净值=%.4f  手续费=%.0f元  成交次数=%d'%(term,tf,len(execs)))
print('C++ 期末净值=3.3885  手续费=34551元  → 应吻合')
