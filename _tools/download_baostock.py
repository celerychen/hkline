# -*- coding: utf-8 -*-
"""用 baostock 下载上证指数 sh.000001 全部日线历史，保存 CSV"""
import os, datetime
import baostock as bs
import pandas as pd

OUT_DIR = r"C:\new_tdx64_reversed\data"
CODE    = "sh.000001"
START   = "1990-12-19"
END     = datetime.date.today().strftime("%Y-%m-%d")

os.makedirs(OUT_DIR, exist_ok=True)

lg = bs.login()
if lg.error_code != "0":
    raise SystemExit(f"login failed: {lg.error_code} {lg.error_msg}")

fields = "date,code,open,high,low,close,preclose,volume,amount,adjustflag,turn,pctChg,tradestatus"
rs = bs.query_history_k_data_plus(CODE, fields, start_date=START, end_date=END,
                                  frequency="d", adjustflag="3")
if rs.error_code != "0":
    raise SystemExit(f"query failed: {rs.error_code} {rs.error_msg}")

rows = []
while rs.next():
    rows.append(rs.get_row_data())

df = pd.DataFrame(rows, columns=rs.fields)
for c in ["open", "high", "low", "close", "preclose", "volume", "amount", "turn", "pctChg"]:
    if c in df.columns:
        df[c] = pd.to_numeric(df[c], errors="coerce")

csv_path = os.path.join(OUT_DIR, f"{CODE.replace('.', '')}_daily.csv")
df.to_csv(csv_path, index=False, encoding="utf-8")
bs.logout()

print(f"rows={len(df)}  range={df['date'].iloc[0]}..{df['date'].iloc[-1]}")
print(f"saved: {csv_path}")
print(df[["date", "open", "high", "low", "close", "volume"]].head(3).to_string(index=False))
print(df[["date", "open", "high", "low", "close", "volume"]].tail(3).to_string(index=False))
