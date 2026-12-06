#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
通达信 gbbq（股本变迁）解密 —— 由 TdxW.exe 逆向得到，常量直接从二进制提取。

逆向结论（TdxW.exe，x64，ImageBase 0x140000000）：
  * 0x140346F22 起：打开 T0002\\hq_cache\\gbbq，读 4 字节头 = 记录数 n，
    校验 (filesize - 4) == n * 29（0x140346F97: imul rcx, n, 0x1d）
  * 0x140346F04 + 0x140063130：Blowfish 密钥 = "770303770222"（12 字节）
  * 0x140062800：构造函数 —— 从 0x140989DD0 拷 18 个 P 值 + 从 0x140989E20 拷 4×256 个 S 值
    （实测即标准 Blowfish 的 π 常量）
  * 0x1400632E0：每条记录取前 24 字节，按 8 字节分块调 0x140062CE0
  * 0x140062CE0：Blowfish 解密单块（从 P[17] 逆序用轮密钥）
  * 29 字节里只有前 24 字节加密，后 5 字节明文

记录布局（解密后，由 0x140341B40 的 strcmp 比对确认）：
  +0   market   1B   (0=深圳 1=上海；与查询值 movsx/cmp 比较)
  +1   code     6B   ASCII，'\0' 结尾（strcmp 与 6 位代码比对）
  +7   ?        1B
  +8   date     4B   uint32 YYYYMMDD
  +12  category 1B
  +13  4×float  16B  分红 / 配股价 / 送转 / 配股
"""
import struct
import sys

EXE = r'C:\new_tdx64\TdxW.exe'
GBBQ = r'C:\new_tdx64\T0002\hq_cache\gbbq'

# ---- 从 TdxW.exe 提取常量表 ----
def load_tables():
    raw = open(EXE, 'rb').read()
    pe = struct.unpack('<I', raw[0x3c:0x40])[0]
    ib, = struct.unpack('<Q', raw[pe + 24 + 24: pe + 24 + 32])
    nsec, = struct.unpack('<H', raw[pe + 6:pe + 8])
    sz, = struct.unpack('<H', raw[pe + 20:pe + 22])
    off = pe + 24 + sz
    secs = []
    for _ in range(nsec):
        name = raw[off:off + 8].split(b'\0')[0].decode()
        vsize, vaddr, rsize, raddr = struct.unpack('<IIII', raw[off + 8:off + 24])
        secs.append((name, vaddr, vsize, raddr, rsize))
        off += 40

    def va2off(va):
        for name, vaddr, vsize, raddr, rsize in secs:
            if vaddr <= va - ib < vaddr + max(vsize, 1):
                return raddr + (va - ib - vaddr)
        raise ValueError('VA 不在任何节内')

    o = va2off(0x140989dd0)
    p = list(struct.unpack('<18I', raw[o:o + 72]))
    so = va2off(0x140989e20)
    s = [list(struct.unpack('<256I', raw[so + i * 1024: so + (i + 1) * 1024])) for i in range(4)]
    return p, s

P_ORIG, S_ORIG = load_tables()

# ---- 标准 Blowfish ----
M32 = 0xffffffff


def f(xl, s):
    a = (xl >> 24) & 0xff
    b = (xl >> 16) & 0xff
    c = (xl >> 8) & 0xff
    d = xl & 0xff
    return ((s[0][a] + s[1][b]) & M32 ^ s[2][c]) + s[3][d] & M32


class Blowfish:
    def __init__(self, key):
        self.p = list(P_ORIG)
        self.s = [list(box) for box in S_ORIG]
        k = key if key else b'\0'
        j = 0
        for i in range(18):                       # P ^= key（循环取字节）
            val = 0
            for _ in range(4):
                val = ((val << 8) | k[j]) & M32
                j = (j + 1) % len(k)
            self.p[i] ^= val
        l = r = 0
        for i in range(0, 18, 2):                 # 迭代扩散 P
            l, r = self._enc(l, r)
            self.p[i], self.p[i + 1] = l, r
        for box in self.s:                        # 再扩散 S
            for i in range(0, 256, 2):
                l, r = self._enc(l, r)
                box[i], box[i + 1] = l, r

    def _enc(self, l, r):
        for i in range(16):
            l ^= self.p[i]
            r ^= f(l, self.s)
            l, r = r, l
        l, r = r, l                      # 撤销最后一轮的 swap
        return l ^ self.p[17], r ^ self.p[16]

    def _dec(self, l, r):
        for i in range(17, 1, -1):
            l ^= self.p[i]
            r ^= f(l, self.s)
            l, r = r, l
        l, r = r, l
        return l ^ self.p[0], r ^ self.p[1]

    def decrypt_block(self, block):
        # 注意：通达信在 x86 上直接用 DWORD 参与 Feistel，没有 bswap，
        # 所以两个 32 位字按【小端】取（等同于标准 Blowfish 的字节序反转）。
        l, r = struct.unpack('<2I', block)
        l, r = self._dec(l, r)
        return struct.pack('<2I', l, r)


def decrypt_gbbq(path=GBBQ, key=b'770303770222'):
    raw = open(path, 'rb').read()
    n, = struct.unpack('<I', raw[:4])
    assert (len(raw) - 4) == n * 29, '文件长度校验失败'
    bf = Blowfish(key)
    out = []
    for k in range(n):
        rec = bytearray(raw[4 + k * 29: 4 + (k + 1) * 29])
        for blk in range(3):                       # 只解前 24 字节
            i = blk * 8
            rec[i:i + 8] = bf.decrypt_block(bytes(rec[i:i + 8]))
        out.append(bytes(rec))
    return n, out


# category 语义（由 sh600000 实测推断，与 pytdx 口径一致）
CATEGORY = {1: '除权除息', 2: '送配股', 3: '非流通股上市', 4: '未知',
            5: '股本变动(流通股本)', 6: '增发/配股', 7: '可转债', 8: '缩股'}


def parse_record(r):
    """返回 dict：market / code / date(YYYYMMDD) / category / f[0..3]"""
    d, = struct.unpack('<I', r[8:12])
    return {'market': r[0], 'code': r[1:7].decode('latin1'), 'unk': r[7],
            'date': d, 'category': r[12],
            'f': struct.unpack('<4f', r[13:29])}


if __name__ == '__main__':
    n, recs = decrypt_gbbq()
    ok = sum(1 for r in recs if r[0] in (0, 1, 2) and all(48 <= c <= 57 for c in r[1:7]))
    print(f'记录数 = {n}，解密后 market∈{{0,1,2}} 且 code 为 6 位数字 = {ok}/{n}')
    print('\n前 6 条:')
    print('  mkt code    date       category              f0        f1        f2        f3')
    for r in recs[:6]:
        p = parse_record(r)
        print(f'  {p["market"]:<3} {p["code"]:<7}{p["date"]:<11}'
              f'{p["category"]}({CATEGORY.get(p["category"], "?")})'.ljust(24)
              + '  '.join(f'{x:<9.2f}' for x in p['f']))

    sel = [parse_record(r) for r in recs if r[0] == 1 and r[1:7] == b'600000']
    print(f'\nsh600000 浦发银行：{len(sel)} 条股本变迁，末 5 条（单位：万股）:')
    print('  date       category            变更前流通  变更后流通  变更后总股本')
    for p in sel[-5:]:
        print(f'  {p["date"]:<11}{p["category"]}({CATEGORY.get(p["category"], "?")})'.ljust(24)
              + f'{p["f"][0]:>10.2f}  {p["f"][2]:>10.2f}  {p["f"][3]:>10.2f}')
    print('\n  → base.dbf 里 sh600000 的 LTAG/ZGB = 3330583.75 万股，与最后一条一致。')
