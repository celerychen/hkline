# -*- coding: utf-8 -*-
"""追踪笔列表尾部的演化"""
import sys

REF_DIR = r"C:\new_tdx64_reversed\src\reference_code\chan.py-main"
sys.path.insert(0, REF_DIR)

from ChanConfig import CChanConfig
from Common.CEnum import KL_TYPE, DATA_FIELD
from Common.CTime import CTime
from KLine.KLine_Unit import CKLine_Unit
from KLine.KLine_List import CKLine_List

DATA_CSV = r"C:\new_tdx64_reversed\data\sh000001_daily.csv"


def parse_time(s):
    return CTime(int(s[0:4]), int(s[5:7]), int(s[8:10]), 0, 0)


def load():
    res = []
    with open(DATA_CSV, "r", encoding="utf-8-sig") as f:
        f.readline()
        for line in f:
            p = line.strip().split(",")
            if len(p) < 6:
                continue
            res.append(CKLine_Unit({
                DATA_FIELD.FIELD_TIME: parse_time(p[0]),
                DATA_FIELD.FIELD_OPEN: float(p[2]),
                DATA_FIELD.FIELD_HIGH: float(p[3]),
                DATA_FIELD.FIELD_LOW: float(p[4]),
                DATA_FIELD.FIELD_CLOSE: float(p[5]),
            }, True))
    return res


def main():
    klus = load()
    config = CChanConfig({"trigger_step": False})
    kl_list = CKLine_List(KL_TYPE.K_DAY, config)
    for i, klu in enumerate(klus):
        klu.set_idx(i)
        klu.kl_type = KL_TYPE.K_DAY
        kl_list.add_single_klu(klu)
        ncnt = len(kl_list.lst)
        if 640 <= ncnt <= 712:
            tail = kl_list.bi_list[-3:]
            s = " | ".join("%s %d->%d%s" % (b.dir.name, b.begin_klc.idx, b.end_klc.idx,
                                            "" if b.is_sure else "?") for b in tail)
            print("klc=%4d n=%3d tail: %s" % (ncnt, len(kl_list.bi_list), s))


if __name__ == "__main__":
    main()
