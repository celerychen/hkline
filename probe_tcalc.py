import re

path = r"C:\new_tdx64\TCalc64.dll"
data = open(path, "rb").read()
print("target:", path, "size:", len(data))
print("=" * 70)

# ---- 1. 全大写标识符候选（通达信函数名 / 关键字 / 绘图属性）----
cands = {}
for m in re.finditer(rb"[A-Z][A-Z0-9_]{1,24}", data):
    t = m.group().decode("ascii")
    cands[t] = cands.get(t, 0) + 1

# 已知通达信常见函数名/属性（用来优先展示）
known = [
    "MA","EMA","SMA","DMA","AMA","EXPMA","MACD","KDJ","RSI","BOLL","WR","BIAS",
    "CCI","ATR","BETA","STD","VAR","VARP","AVEDEV","SLOPE","FORCAST","CORR",
    "REF","REFV","RELDATE","RELBARS","BARSCOUNT","BARSLAST","BARSSINCE","BARSSINCEN",
    "CROSS","LONGCROSS","BACKSET","FILTER","SUM","SUMBARS","COUNT","HHV","LLV",
    "HHVBARS","LLVBARS","MAX","MIN","ABS","SQRT","LN","LOG","EXP","POW","SIN","COS",
    "TAN","ASIN","ACOS","ATAN","CEILING","FLOOR","INTPART","FRACPART","ROUND",
    "MOD","NOT","AND","OR","IF","IFF","IFN","TESTSKIP","SIGN","REVERSE","SORT",
    "WINNER","COST","WINNERB","LWINNER","PPART","PWINNER","COSTEX","PROFIT",
    "CAPITAL","VOL","VOLDATA","AMOUNT","CLOSE","OPEN","HIGH","LOW","VOLUME",
    "STICKLINE","DRAWTEXT","DRAWICON","DRAWLINE","DRAWBAND","PARTLINE","PLOYLINE",
    "DRAWNUMBER","DRAWNUMBER_FIX","VERTLINE","HORLINE","DRAWKLINE","DRAWRECT",
    "DRAWTEXT_FIX","DRAWTEXTABS","DRAWICON_FIX","DRAWMOVETEXT","DRAWBMP",
    "NODRAW","COLORSTICK","VOLSTICK","LINESTICK","STICK","DOTLINE","POINTDOT",
    "CIRCLEDOT","LINETHICK","DRAWABOVE","DRAWORDER","ALIGN","VALIGN","NOAXIS",
    "COLORRED","COLORGREEN","COLORBLUE","COLORWHITE","COLORYELLOW","COLORBLACK",
    "COLORCYAN","COLORMAGENTA","COLORGRAY","COLORBROWN","COLORRGB",
    "TOTAL","TOTALBARSCOUNT","TOTALFZNUM","DATETYPE","DATE","DAY","TIME","YEAR",
    "MONTH","WEEK","WEEKDAY","HOUR","MINUTE","SECOND","PERIOD","CURRBARSCOUNT",
    "CONST","LAST","EVERY","EXIST","EXISTR","BETWEEN","RANGE","FIND","FINDF",
    "INBLOCK","NAMELIKE","CODELIKE","BLOCKNAME","BLOCKSETNUM","SELF","SELFDATA",
    "CATEGORY","FINANCE","DYNAINFO","MARKETTYPE","MARKETNAME","ASKPRICE","BIDPRICE",
    "NEG","POS","PART","PARTLINE_EX","SAR","ZIG","ZIGZAG","PEAK","TROUGH",
    "SARB","SARTURN","TROUGHBARS","PEAKBARS","SIGNALS","WIDTH","VARPERIOD",
    "TOPRANGE","LOWRANGE","PERCENT","LOD","HOD","TREND","CHECKSIG","TOPFILTER",
]
present = sorted([k for k in known if k in cands])
print("[1] 已知通达信函数/属性命中：%d 个" % len(present))
for i in range(0, len(present), 8):
    print("   " + ", ".join(present[i:i+8]))

print()
print("[2] 其他高频大写标识符（可能是函数/关键字，按出现次数）")
others = [(k, v) for k, v in cands.items()
          if k not in known and v >= 2 and len(k) >= 2]
others.sort(key=lambda x: -x[1])
print("   共 %d 个，前 60：" % len(others))
for i in range(0, min(60, len(others)), 6):
    print("   " + ", ".join("%s(%d)" % (k, v) for k, v in others[i:i+6]))

# ---- 3. GBK 中文：语法 / 错误提示 ----
print()
print("[3] 中文提示语（GBK 解码，含语法/错误/表达式等关键词的上下文）")
keys = ["语法", "表达式", "括号", "分号", "未知", "函数", "变量", "参数",
        "无效", "非法", "不支持", "缺少", "多余", "错误"]
seen = set()
for kw in keys:
    gbk = kw.encode("gbk")
    for m in re.finditer(re.escape(gbk), data):
        off = m.start()
        lo = max(0, off - 40)
        hi = min(len(data), off + 90)
        chunk = data[lo:hi]
        try:
            txt = chunk.decode("gbk", errors="replace")
        except Exception:
            continue
        txt = "".join(ch if (ch.isprintable() or ord(ch) > 0x2000) else " " for ch in txt)
        txt = re.sub(r"\s+", " ", txt).strip()
        if len(txt) < 4:
            continue
        key = txt[:40]
        if key in seen:
            continue
        seen.add(key)
        print("   [%s@0x%X] %s" % (kw, off, txt))
        break
    if len(seen) >= 16:
        break
