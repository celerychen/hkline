#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""从 TdxW.exe 提取 Blowfish 的 P/S 常量表，生成 src/BlowfishTables.h

为什么要生成而不是手抄：
  P（18 个）与 S（4×256 个）共 1042 个 dword，手抄必错。这些常量在 TdxW.exe 里是
  静态数据（VA 0x140989DD0 / 0x140989E20），直接从二进制读出来最保险。
  实测两者就是标准 π 派生值（P[0]=0x243f6a88, S[0][0]=0xd1310ba6），
  本脚本会断言这一点，防止提取偏了却看不出来。

用法：
  python _tools/gen_blowfish_tables.py            # 写到 src/BlowfishTables.h
  python _tools/gen_blowfish_tables.py --check    # 只校验，不写文件
"""
import argparse
import os
import struct
import sys

EXE = r'C:\new_tdx64\TdxW.exe'
OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                   'src', 'BlowfishTables.h')

VA_P = 0x140989DD0
VA_S = 0x140989E20

PI_P0 = 0x243F6A88
PI_S0 = 0xD1310BA6


def load_sections(raw):
    pe = struct.unpack('<I', raw[0x3c:0x40])[0]
    image_base, = struct.unpack('<Q', raw[pe + 24 + 24: pe + 24 + 32])
    section_count, = struct.unpack('<H', raw[pe + 6: pe + 8])
    optional_size, = struct.unpack('<H', raw[pe + 20: pe + 22])
    cursor = pe + 24 + optional_size
    sections = []
    for _ in range(section_count):
        name = raw[cursor:cursor + 8].split(b'\0')[0].decode('latin1')
        virtual_size, virtual_addr, raw_size, raw_addr = struct.unpack(
            '<IIII', raw[cursor + 8: cursor + 24])
        sections.append((name, virtual_addr, virtual_size, raw_addr, raw_size))
        cursor += 40
    return image_base, sections


def va_to_offset(sections, image_base, va):
    rva = va - image_base
    for name, virtual_addr, virtual_size, raw_addr, raw_size in sections:
        if virtual_addr <= rva < virtual_addr + max(virtual_size, 1):
            return raw_addr + (rva - virtual_addr)
    raise ValueError('VA 0x%X 不在任何节内' % va)


def read_tables(exe_path):
    raw = open(exe_path, 'rb').read()
    image_base, sections = load_sections(raw)
    offset_p = va_to_offset(sections, image_base, VA_P)
    offset_s = va_to_offset(sections, image_base, VA_S)
    p_values = list(struct.unpack('<18I', raw[offset_p:offset_p + 72]))
    s_values = [list(struct.unpack('<256I', raw[offset_s + i * 1024: offset_s + (i + 1) * 1024]))
                for i in range(4)]
    return p_values, s_values


def render(p_values, s_values):
    lines = []
    lines.append('// 本文件由 _tools/gen_blowfish_tables.py 自动生成，请勿手改。')
    lines.append('// 数据来源：%s  VA 0x%X（P，18 个）/ 0x%X（S，4×256 个）' % (EXE, VA_P, VA_S))
    lines.append('// 实测为标准 Blowfish 的 π 派生常量（P[0]=0x243f6a88, S[0][0]=0xd1310ba6）。')
    lines.append('#pragma once')
    lines.append('')
    lines.append('#include <cstdint>')
    lines.append('')
    lines.append('namespace blowfish_tables {')
    lines.append('')
    lines.append('static const uint32_t kInitP[18] = {')
    for i in range(0, 18, 6):
        chunk = ', '.join('0x%08Xu' % value for value in p_values[i:i + 6])
        lines.append('    ' + chunk + ',')
    lines.append('};')
    lines.append('')
    lines.append('static const uint32_t kInitS[4][256] = {')
    for box in range(4):
        lines.append('    {')
        for i in range(0, 256, 6):
            chunk = ', '.join('0x%08Xu' % value for value in s_values[box][i:i + 6])
            lines.append('        ' + chunk + ',')
        lines.append('    },')
    lines.append('};')
    lines.append('')
    lines.append('}  // namespace blowfish_tables')
    lines.append('')
    return '\n'.join(lines)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--check', action='store_true', help='只校验，不写文件')
    args = parser.parse_args()

    if not os.path.exists(EXE):
        print('找不到 %s' % EXE)
        return 1

    p_values, s_values = read_tables(EXE)
    if p_values[0] != PI_P0:
        print('P[0]=0x%08X，预期 0x%08X —— 提取位置错了' % (p_values[0], PI_P0))
        return 1
    if s_values[0][0] != PI_S0:
        print('S[0][0]=0x%08X，预期 0x%08X —— 提取位置错了' % (s_values[0][0], PI_S0))
        return 1
    print('P[0]=0x%08X  S[0][0]=0x%08X  与标准 π 常量一致' % (p_values[0], s_values[0][0]))

    text = render(p_values, s_values)
    if args.check:
        if os.path.exists(OUT):
            current = open(OUT, 'r', encoding='utf-8').read()
            print('已存在文件与当前提取结果%s' % ('一致' if current == text else '**不一致**'))
        else:
            print('目标文件不存在：%s' % OUT)
        return 0

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, 'w', encoding='utf-8', newline='\r\n') as stream:
        stream.write(text)
    print('已写入 %s（%d 字节）' % (OUT, os.path.getsize(OUT)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
