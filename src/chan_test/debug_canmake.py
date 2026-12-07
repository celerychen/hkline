# -*- coding: utf-8 -*-
"""在 klc=688 处检查 can_make_bi(687, 684) 的三项条件"""
import sys

REF_DIR = r"C:\new_tdx64_reversed\src\reference_code\chan.py-main"
sys.path.insert(0, REF_DIR)

from ChanConfig import CChanConfig
from Common.CEnum import KL_TYPE, DATA_FIELD
from Common.CTime import CTime
from KLine.KLine_Unit import CKLine_Unit
from KLine.KLine_List import CKLine_List
from Bi.BiList import end_is_peak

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
        if ncnt >= 688:
            bl = kl_list.bi_list
            k687 = kl_list.lst[687]
            last_end = bl.last_end
            print("ncnt", ncnt, "last_end", last_end.idx if last_end else None)
            print("687 fx", k687.fx, "dir", k687.dir)
            print("bi tail", [(b.dir.name, b.begin_klc.idx, b.end_klc.idx, b.is_sure) for b in bl.bi_list[-3:]])
            print("span", bl.get_klc_span(k687, last_end))
            for idx in (683, 684, 685, 686, 687):
                k = kl_list.lst[idx]
                print("  klc", idx, "min_low", k.get_klu_min_low(), "max_high", k.get_klu_max_high(),
                      "low", k.low, "high", k.high, "next", k.next.idx, "gap", k.has_gap_with_next())
            print("satisfy_span", bl.satisfy_bi_span(k687, last_end))
            print("fx_valid", last_end.check_fx_valid(k687, bl.config.bi_fx_check))
            print("end_is_peak", end_is_peak(last_end, k687))
            print("can_make_bi", bl.can_make_bi(k687, last_end))
            break
        if ncnt > 690:
            break


if __name__ == "__main__":
    main()
