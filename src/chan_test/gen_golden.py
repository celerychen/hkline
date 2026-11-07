# -*- coding: utf-8 -*-
"""
缠论 golden 基准生成：读 data/sh000001_daily.csv，用 chan.py 计算，输出 JSON 供 C++ 对拍。
"""
import sys
import os
import json
import types

REF_DIR = r"C:\new_tdx64_reversed\src\reference_code\chan.py-main"
sys.path.insert(0, REF_DIR)

from Chan import CChan
from ChanConfig import CChanConfig
from Common.CEnum import KL_TYPE, AUTYPE, DATA_FIELD
from Common.CTime import CTime
from KLine.KLine_Unit import CKLine_Unit
from DataAPI.CommonStockAPI import CCommonStockApi

DATA_CSV = r"C:\new_tdx64_reversed\data\sh000001_daily.csv"
OUT_JSON = os.path.join(os.path.dirname(os.path.abspath(__file__)), "golden.json")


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
                }, autofix=True)

    def SetBasciInfo(self):
        pass

    @classmethod
    def do_init(cls):
        pass

    @classmethod
    def do_close(cls):
        pass


# 注册为 custom 数据源
import DataAPI  # noqa: E402
_mod = types.ModuleType("DataAPI.golden_api")
_mod.GoldenApi = GoldenApi
sys.modules["DataAPI.golden_api"] = _mod


def fnum(x):
    return None if x is None else round(float(x), 6)


def main():
    config = CChanConfig({"trigger_step": False})
    chan = CChan(code="sh000001", data_src="custom:golden_api.GoldenApi",
                 lv_list=[KL_TYPE.K_DAY], config=config, autype=AUTYPE.NONE)
    lv = chan[0]

    out = {"bi": [], "seg": [], "segseg": [], "zs": [], "segzs": [],
           "bsp": [], "segbsp": [], "klc": []}

    # 合并K线
    for klc in lv.lst:
        out["klc"].append({
            "idx": klc.idx,
            "dir": klc.dir.name,
            "fx": klc.fx.name,
            "low": fnum(klc.low),
            "high": fnum(klc.high),
            "klu_cnt": len(klc.lst),
        })

    # 笔
    for bi in lv.bi_list:
        out["bi"].append({
            "idx": bi.idx, "dir": bi.dir.name,
            "begin_klc": bi.begin_klc.idx, "end_klc": bi.end_klc.idx,
            "begin_klu": bi.get_begin_klu().idx, "end_klu": bi.get_end_klu().idx,
            "is_sure": bool(bi.is_sure),
            "begin_val": fnum(bi.get_begin_val()), "end_val": fnum(bi.get_end_val()),
        })

    # 线段
    for seg in lv.seg_list:
        out["seg"].append({
            "idx": seg.idx, "dir": seg.dir.name,
            "start_bi": seg.start_bi.idx, "end_bi": seg.end_bi.idx,
            "is_sure": bool(seg.is_sure),
            "begin_val": fnum(seg.get_begin_val()), "end_val": fnum(seg.get_end_val()),
        })

    # 线段的线段
    for seg in lv.segseg_list:
        out["segseg"].append({
            "idx": seg.idx, "dir": seg.dir.name,
            "start_bi": seg.start_bi.idx, "end_bi": seg.end_bi.idx,
            "is_sure": bool(seg.is_sure),
        })

    # 中枢
    for zi, zs in enumerate(lv.zs_list):
        out["zs"].append({
            "idx": zi,
            "begin_bi": zs.begin_bi.idx, "end_bi": zs.end_bi.idx,
            "low": fnum(zs.low), "high": fnum(zs.high),
            "peak_low": fnum(zs.peak_low), "peak_high": fnum(zs.peak_high),
            "is_sure": bool(zs.is_sure),
        })

    # 线段中枢
    for zi, zs in enumerate(lv.segzs_list):
        out["segzs"].append({
            "idx": zi,
            "begin_bi": zs.begin_bi.idx, "end_bi": zs.end_bi.idx,
            "low": fnum(zs.low), "high": fnum(zs.high),
            "is_sure": bool(zs.is_sure),
        })

    # 笔买卖点
    for bsp in lv.bs_point_lst.getSortedBspList():
        out["bsp"].append({
            "bi_idx": bsp.bi.idx,
            "is_buy": bool(bsp.is_buy),
            "type": bsp.type2str(),
            "klu_idx": bsp.klu.idx,
            "price": fnum(bsp.bi.get_end_val()),
        })

    # 线段买卖点
    for bsp in lv.seg_bs_point_lst.getSortedBspList():
        out["segbsp"].append({
            "bi_idx": bsp.bi.idx,
            "is_buy": bool(bsp.is_buy),
            "type": bsp.type2str(),
            "klu_idx": bsp.klu.idx,
            "price": fnum(bsp.bi.get_end_val()),
        })

    with open(OUT_JSON, "w", encoding="utf-8") as f:
        json.dump(out, f, ensure_ascii=False, indent=2)

    print("wrote", OUT_JSON)
    print("klc=%d bi=%d seg=%d segseg=%d zs=%d segzs=%d bsp=%d segbsp=%d" % (
        len(out["klc"]), len(out["bi"]), len(out["seg"]), len(out["segseg"]),
        len(out["zs"]), len(out["segzs"]), len(out["bsp"]), len(out["segbsp"])))


if __name__ == "__main__":
    main()
