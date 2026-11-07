# -*- coding: utf-8 -*-
"""用 peak 合并模式复现"中枢合并"（sub_zs_lst 非空），用于验证 sub_zs 绘制"""
import sys, os, types

REF_DIR = r"C:\new_tdx64_reversed\src\reference_code\chan.py-main"
sys.path.insert(0, REF_DIR)

from Chan import CChan
from ChanConfig import CChanConfig
from Common.CEnum import KL_TYPE, AUTYPE, DATA_FIELD
from Common.CTime import CTime
from KLine.KLine_Unit import CKLine_Unit
from DataAPI.CommonStockAPI import CCommonStockApi

DATA_CSV = r"C:\new_tdx64_reversed\data\sh000001_daily.csv"


def parse_time(s):
    return CTime(int(s[0:4]), int(s[5:7]), int(s[8:10]), 0, 0)


class GoldenApi(CCommonStockApi):
    def get_kl_data(self):
        with open(DATA_CSV, "r", encoding="utf-8-sig") as f:
            f.readline()
            for line in f:
                p = line.strip().split(",")
                if len(p) < 6:
                    continue
                yield CKLine_Unit({
                    DATA_FIELD.FIELD_TIME: parse_time(p[0]),
                    DATA_FIELD.FIELD_OPEN: float(p[2]),
                    DATA_FIELD.FIELD_HIGH: float(p[3]),
                    DATA_FIELD.FIELD_LOW: float(p[4]),
                    DATA_FIELD.FIELD_CLOSE: float(p[5]),
                }, True)

    def SetBasciInfo(self):
        pass

    @classmethod
    def do_init(cls):
        pass

    @classmethod
    def do_close(cls):
        pass


import DataAPI
_mod = types.ModuleType("DataAPI.golden_api")
_mod.GoldenApi = GoldenApi
sys.modules["DataAPI.golden_api"] = _mod


def run(mode, algo="normal"):
    config = CChanConfig({"trigger_step": False, "zs_combine_mode": mode, "zs_algo": algo})
    chan = CChan(code="sh000001", data_src="custom:golden_api.GoldenApi",
                 lv_list=[KL_TYPE.K_DAY], config=config, autype=AUTYPE.NONE)
    lv = chan[0]
    zs = lv.zs_list
    n_sub = sum(1 for z in zs if z.sub_zs_lst)
    tot = sum(len(z.sub_zs_lst) for z in zs)
    print("mode=%-5s algo=%-9s zs=%d  with_sub=%d  total_sub=%d" % (mode, algo, len(zs), n_sub, tot))


def main():
    run("zs", "normal")
    run("peak", "normal")
    run("zs", "over_seg")
    run("peak", "over_seg")


if __name__ == "__main__":
    main()
