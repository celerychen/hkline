import re

path = r"C:\new_tdx64\TCalc64.dll"
data = open(path, "rb").read()

# GBK 汉字连续串（>=4 个汉字），连带附近可打印 ASCII
pat = rb"(?:[\x81-\xFE][\x40-\xFE]){4,}"
out = []
seen = set()
for m in re.finditer(pat, data):
    s, e = m.start(), m.end()
    # 向前吞 ASCII 可打印
    lo = s
    while lo > 0 and 0x20 <= data[lo-1] <= 0x7E:
        lo -= 1
    # 向后吞 ASCII 可打印
    hi = e
    while hi < len(data) and 0x20 <= data[hi] <= 0x7E:
        hi += 1
    chunk = data[lo:hi]
    try:
        txt = chunk.decode("gbk", errors="replace")
    except Exception:
        continue
    txt = re.sub(r"[^\u4e00-\u9fff\u0020-\u007e\u3000-\u303f\uff00-\uffef]", " ", txt)
    txt = re.sub(r"\s+", " ", txt).strip()
    if len(txt) < 8:
        continue
    key = txt[:30]
    if key in seen:
        continue
    seen.add(key)
    out.append((m.start(), txt))

print("TCalc64.dll 中文串（去重后）：%d 条" % len(out))
print("=" * 78)
# 优先展示与「语法/词法/解析/报错/限制」相关的
key_kw = ["语法", "单词", "字符", "运算符", "输出", "参数", "变量", "函数", "分号",
          "括号", "逗号", "表达式", "错误", "失败", "不支持", "无效", "非法",
          "缺少", "多余", "嵌套", "最大", "不能超过", "超限", "未知"]
hit = [t for t in out if any(k in t[1] for k in key_kw)]
print(">>> 与词法/语法/限制相关：%d 条" % len(hit))
for off, txt in hit[:60]:
    print("[@0x%X] %s" % (off, txt[:220]))
print()
print(">>> 其余（前 40 条，含公式帮助/函数名释义）")
rest = [t for t in out if t not in hit]
for off, txt in rest[:40]:
    print("[@0x%X] %s" % (off, txt[:180]))
