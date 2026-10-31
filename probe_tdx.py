import re, sys, os

path = r"C:\new_tdx64\TdxW.exe"
data = open(path, "rb").read()
print("file:", path, "size:", len(data))
print("=" * 60)

print("[1] ASCII 关键字 / 函数名命中次数")
ascii_kws = [b"STICKLINE", b"DRAWTEXT", b"DRAWICON", b"DRAWLINE", b"DRAWBAND",
             b"PARTLINE", b"PLOYLINE", b"DRAWNUMBER", b"VERTLINE", b"DRAWKLINE",
             b"NODRAW", b"COLORSTICK", b"VOLSTICK", b"LINESTICK", b"LINETHICK",
             b"DOTLINE", b"POINTDOT", b"CIRCLEDOT", b"DRAWABOVE", b"ALIGN1",
             b"CROSS", b"LONGCROSS", b"TESTSKIP", b"REVERSE", b"BACKSET",
             b"FILTER", b"BARSLAST", b"TOTALBARSCOUNT", b"WINNER", b"COST"]
for kw in ascii_kws:
    n = len(re.findall(re.escape(kw), data))
    if n:
        print("   %-16s %d" % (kw.decode(), n))

print()
print("[2] GBK 中文关键词命中（通达信真实提示语）")
zh_kws = ["语法", "函数", "变量", "参数", "未知", "错误", "公式", "指标",
          "未定义", "不支持", "不能", "缺少", "多余", "无效", "非法",
          "引用", "周期", "输出", "语句", "表达式", "括号", "分号", "冒号"]
hits = {}
for zh in zh_kws:
    try:
        gbk = zh.encode("gbk")
    except Exception:
        continue
    idxs = [m.start() for m in re.finditer(re.escape(gbk), data)]
    if idxs:
        hits[zh] = idxs
        print("   %-6s %d 处  首处偏移 0x%X" % (zh, len(idxs), idxs[0]))

print()
print("[3] 中文上下文抽样（GBK 解码，前后 120 字节）")
shown = 0
for zh, idxs in hits.items():
    for off in idxs[:2]:
        lo = max(0, off - 60)
        hi = min(len(data), off + 120)
        chunk = data[lo:hi]
        try:
            txt = chunk.decode("gbk", errors="replace")
        except Exception:
            continue
        # 只保留可打印/中文，压缩成一行
        txt = "".join(ch if (ch.isprintable() or ord(ch) > 0x2000) else "." for ch in txt)
        print("   [%s @0x%X] %s" % (zh, off, txt))
        shown += 1
        if shown >= 18:
            break
    if shown >= 18:
        break
