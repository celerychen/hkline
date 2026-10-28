# -*- coding: utf-8 -*-
"""分析 calc_functions.txt：剔除内部码，按类别归组，为公式库实现规划提供底数"""
import re, sys
try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

PATH = r"C:\new_tdx64_reversed\_tools\calc_functions.txt"
names = [l.strip() for l in open(PATH, encoding="utf-8") if l.strip()]

def is_internal(n):
    # A001 / B008 / A79 / A7H 这类内部码
    return bool(re.fullmatch(r"[A-Z][0-9]{2,3}", n)) or bool(re.fullmatch(r"[A-Z][0-9][A-Z]", n))

valid = [n for n in names if not is_internal(n)]
print(f"总计 {len(names)}，剔除内部码后 {len(valid)}\n")

GROUPS = {
    "①均线/平滑": ["MA","EMA","SMA","DMA","WMA","EXPMA","MEMA","TMA","MEA","EMV"],
    "②引用/时序": ["REF","REFX","REFV","BARSCOUNT","BARSLAST","BARSLASTCOUNT","BARSSINCE","BARSSINCEN","BARSNEXT","BACKSET","VALUEWHEN","CURRBARSCOUNT","TOTALBARSCOUNT","ISLASTBAR","TIME","DATE","YEAR","MONTH","DAY","HOUR","MINUTE","WEEKDAY"],
    "③极值/统计": ["HHV","LLV","HHVBARS","LLVBARS","HOD","LOD","CONST","AVEDEV","BETA","DEVSQ","STD","STDP","VAR","VARP","COVAR","SLOPE","FORCAST","CORREL"],
    "④逻辑/条件": ["AND","OR","NOT","IF","IFC","CROSS","LONGCROSS","BETWEEN","COUNT","SUM","EVERY","EXIST","FILTER","RANGE","UPNDAY","DOWNNDAY","NDAY","TESTSKIP","DRAWNULL","MAX","MIN"],
    "⑤数学": ["ABS","ACOS","ASIN","ATAN","COS","SIN","TAN","EXP","LN","LOG","SQRT","POW","MOD","INTPART","CEILING","FLOOR","SIGN","ROUND","REVERSE","SGN"],
    "⑥形态/波段": ["ZIG","PEAK","PEAKBARS","TROUGH","TROUGHBARS","SAR","BAND","MACD","KDJ","RSI","BOLL","BIAS","ATR","OBV","CCI","DMI","ADX","ADXR","ARMS","ASI","AROON","BBI","BBIBOLL","DPO","WVAD","ROC","MTM","PSY","VR","WR","TRIX","CR","BR","AR","AD","ADL","ADR","ADTM","AMV","ASI","ATR","CHO","CYR","DBCD","DDI","DMA","EMV","LWR","MASS","MIKE","OBV","OSC","ROC","RCC","SMI","SRMI","TAPI","TR","VHF","VMA","VOL","VR","WR","WVAD"],
    "⑦量价": ["VOL","AMOUNT","AMO","ACTINVOL","ACTOUTVOL","ADVANCE","DECLINE","VWAP","BID","ASK","AVGBIDPX","AVGOFFERPX"],
    "⑧绘图": ["STICKLINE","DRAWICON","DRAWTEXT","DRAWNUMBER","DRAWLINE","POLYLINE","DRAWKLINE","DRAWBAND","PLOYLINE","ALIGNRIGHT"],
    "⑨财务/基本面": ["FINANCE","COST","DYNAINFO","CAPITAL","VOLINSTK","PPI","BETAVALUE"],
}

assigned = set()
for g, kws in GROUPS.items():
    hit = [k for k in kws if k in valid]
    assigned.update(hit)
    print(f"{g} ({len(hit)}): {' '.join(hit)}")

rest = [n for n in valid if n not in assigned]
print(f"\n未归类 {len(rest)}（前 100）:")
print("  " + " ".join(rest[:100]))
