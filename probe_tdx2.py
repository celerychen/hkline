import re, os, sys

base = r"C:\new_tdx64"
cands = ["TEvalExp.dll", "TCalc64.dll", "Calcer.dll", "TDataParse.dll",
         "TQQCalc64.dll", "TdxW.exe", "TdxSP.exe", "TDXDeep.dll", "invest64.dll"]

ascii_kws = [b"STICKLINE", b"DRAWTEXT", b"DRAWICON", b"DRAWLINE", b"DRAWBAND",
             b"PARTLINE", b"PLOYLINE", b"DRAWNUMBER", b"VERTLINE", b"DRAWKLINE",
             b"NODRAW", b"COLORSTICK", b"VOLSTICK", b"LINESTICK", b"LINETHICK",
             b"DOTLINE", b"POINTDOT", b"CIRCLEDOT", b"DRAWABOVE", b"CROSS",
             b"LONGCROSS", b"BACKSET", b"BARSLAST", b"TOTALBARSCOUNT",
             b"WINNER", b"COST", b"TESTSKIP", b"REVERSE", b"FILTER"]
gbk_kws = ["语法", "未知", "函数", "变量", "参数", "错误", "公式", "表达式",
           "括号", "分号", "未定义", "不支持", "非法", "无效"]

print("%-16s %-10s %s" % ("文件", "大小", "命中"))
print("=" * 100)
for name in cands:
    p = os.path.join(base, name)
    if not os.path.exists(p):
        print("%-16s (不存在)" % name)
        continue
    data = open(p, "rb").read()
    found = []
    for kw in ascii_kws:
        n = len(re.findall(re.escape(kw), data))
        if n:
            found.append("%s:%d" % (kw.decode(), n))
    for zh in gbk_kws:
        try:
            gbk = zh.encode("gbk")
        except Exception:
            continue
        n = len(re.findall(re.escape(gbk), data))
        if n:
            found.append("[%s]:%d" % (zh, n))
    print("%-16s %-10d %s" % (name, len(data), ", ".join(found) if found else "—"))
