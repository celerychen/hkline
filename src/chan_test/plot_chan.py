# -*- coding: utf-8 -*-
"""用 chan.py 官方 Plot 出参考图（含笔/线段/中枢/买卖点），用于对比 C++ 渲染"""
import sys, os, types
import matplotlib
matplotlib.use("Agg")

REF_DIR = r"C:\new_tdx64_reversed\src\reference_code\chan.py-main"
sys.path.insert(0, REF_DIR)

from Chan import CChan
from ChanConfig import CChanConfig
from Common.CEnum import KL_TYPE, AUTYPE, DATA_FIELD
from Common.CTime import CTime
from KLine.KLine_Unit import CKLine_Unit
from DataAPI.CommonStockAPI import CCommonStockApi

DATA_CSV = r"C:\new_tdx64_reversed\data\sh000001_daily.csv"
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "chan_py_plot.png")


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

from Plot.PlotDriver import CPlotDriver


def main():
    config = CChanConfig({"trigger_step": False})
    chan = CChan(code="sh000001", data_src="custom:golden_api.GoldenApi",
                 lv_list=[KL_TYPE.K_DAY], config=config, autype=AUTYPE.NONE)
    plot = CPlotDriver(chan, plot_config={"plot_kline": True, "plot_bi": True,
                                          "plot_seg": True, "plot_zs": True, "plot_bsp": True})
    plot.figure.savefig(OUT, dpi=100)
    print("saved", OUT)


if __name__ == "__main__":
    main()
