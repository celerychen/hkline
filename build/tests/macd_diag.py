import struct, json, bisect, math
CAP, LOT = 1e5, 100
BR,SR,MC = 0.00026,0.00126,5.0
data = open(r'C:\new_tdx64\vipdoc\sh\lday\sh600000.day','rb').read(); n=len(data)//32; rows=[]
for i in range(n):
    dt,o,h,l,c,a,v,r = struct.unpack_from('<IIIIIfII',data,i*32); rows.append((dt,o/100.,h/100.,l/100.,c/100.))
rows.sort()
fac = json.load(open('database/adjust_factors.json',encoding='utf-8'))['stocks']['sh600000']['factors']
fd=[int(x['date'].replace('-','')) for x in fac]; fb=[float(x['back']) for x in fac]
def bk(t):
    i=bisect.bisect_right(fd,t)-1; return fb[i] if i>=0 else 1.
raw=rows; N=len(raw); back=[bk(dt) for dt,*_ in rows]
fore=[b/back[-1] for b in back]                       # 前复权因子 = 后复权/末后复权
adj_back=[(dt,o*b,h*b,l*b,c*b) for (dt,o,h,l,c),b in zip(rows,back)]   # 后复权
adj_fore=[(dt,o*f,h*f,l*f,c*f) for (dt,o,h,l,c),f in zip(rows,fore)]   # 前复权

# 指标一律后复权 MACD → 信号（成交索引）
cl=[x[4] for x in adj_back]
kf,ks,kd=2/13,2/27,2/10; ef=es=cl[0]; dea=0.; dif=[]; deas=[]
for i in range(N):
    px=cl[i]
    if i>0: ef=px*kf+ef*(1-kf); es=px*ks+es*(1-ks)
    v=ef-es; dea=v*kd+dea*(1-kd); dif.append(v); deas.append(dea)
sig={}
for i in range(1,N):
    if dif[i-1]<=deas[i-1] and dif[i]>deas[i]: sig[i+1]=1.
    if dif[i-1]>=deas[i-1] and dif[i]<deas[i]: sig[i+1]=0.
execs={k:v for k,v in sig.items() if k<=N-1}

def run(px_series, adj):   # px_series: [(dt,o,h,l,c)]; adj: 复权因子列表 or None(不调整)
    cash,shares,peak=CAP,0.,1.; tf=0.; navs=[]
    for t in range(N):
        dt,o,h,l,c=px_series[t]
        if adj is not None and t>0 and adj[t-1]>0: shares*=adj[t]/adj[t-1]
        if t in execs:
            tg=execs[t]; eq=cash+shares*o
            ts=math.floor(tg*eq/(o*LOT))*LOT if tg>=0 else -math.floor(-tg*eq/(o*LOT))*LOT
            d0=ts-shares
            if d0>0:
                ma=math.floor(cash/(o*(1+BR)*LOT))*LOT
                if d0>ma: ts=shares+max(0.,ma)
            delta=ts-shares
            if abs(delta)*o>1.:
                fee=max(abs(delta)*o*(SR if delta<0 else BR),MC); tf+=fee
                cash-=delta*o+fee; shares=ts
        nav=(cash+shares*c)/CAP; navs.append(nav); peak=max(peak,nav)
    mdd=max((peak-navs[t]) for t in range(N)) # rough
    return navs[-1], tf

for name,series,adj in [("不复权+因子", raw, back), ("前复权", adj_fore, None), ("后复权", adj_back, None)]:
    tn,tf=run(series,adj)
    print('%-12s 期末净值=%.4f 手续费=%.0f元  (首开=%.3f 末收=%.3f)'%(name,tn,tf,series[1][1],series[-1][4]))
