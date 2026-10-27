# -*- coding: utf-8 -*-
"""修正 baostock 日线 CSV 里成交量的 ×100 脏数据。

判据（三重自校验，缺一不放行）：
  1. 该行 amount/volume 偏离全表中位数 8 倍以上（明显不合理）
  2. volume/100 后 amount/volume 落回中位数的 [0.5, 2] 倍区间
  3. volume/100 后 volume/turn（隐含总股本）仍与该行的换手率自洽
满足即把 volume 与 turn 同时除以 100（两者是同比例膨胀的，改一个另一个就不自洽）。

不做的事：不去动"金额"列。1994-05-30 那种是 amount 偏小、volume 与 turn 自洽，
除以 100 自校验通不过，脚本会自动跳过。
"""
import csv
import statistics
import sys

CSV_PATH = r"C:\new_tdx64_reversed\data\sh000001_daily.csv"


def main() -> int:
    with open(CSV_PATH, encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        fieldnames = reader.fieldnames
        rows = list(reader)

    ratios = []
    for row in rows:
        vol = float(row["volume"] or 0)
        amt = float(row["amount"] or 0)
        if vol > 0 and amt > 0:
            ratios.append(amt / vol)
    median_ratio = statistics.median(ratios)
    print(f"行数={len(rows)}  金额/成交量中位数={median_ratio:.3f} 元/股")

    fixed = 0
    for row in rows:
        vol = float(row["volume"] or 0)
        amt = float(row["amount"] or 0)
        turn = float(row["turn"] or 0)
        if vol <= 0 or amt <= 0:
            continue
        ratio = amt / vol
        if median_ratio / 8 <= ratio <= median_ratio * 8:
            continue                                  # 正常行

        scaled_vol = vol / 100.0
        scaled_turn = turn / 100.0
        scaled_ratio = amt / scaled_vol
        if not (median_ratio * 0.5 <= scaled_ratio <= median_ratio * 2):
            print(f"  [跳过] {row['date']} vol={vol:,.0f} 比值={ratio:.3f} "
                  f"-> /100 后比值={scaled_ratio:.3f} 仍不合理（可能是金额列有问题）")
            continue
        if turn > 0:
            implied_before = vol / turn
            implied_after = scaled_vol / scaled_turn
            if abs(implied_after - implied_before) > implied_before * 1e-6:
                print(f"  [跳过] {row['date']} 隐含总股本不自洽")
                continue

        print(f"  [修正] {row['date']} volume {vol:,.0f} -> {scaled_vol:,.0f} "
              f"(比值 {ratio:.3f} -> {scaled_ratio:.3f})；turn {turn:.6f} -> {scaled_turn:.6f}")
        row["volume"] = f"{scaled_vol:.0f}"
        if turn > 0:
            row["turn"] = f"{scaled_turn:.8f}".rstrip("0").rstrip(".")
        fixed += 1

    if fixed == 0:
        print("没有需要修正的行（数据已是干净的）")
        return 0

    with open(CSV_PATH, "w", encoding="utf-8", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=fieldnames)
        writer.writeheader()
        writer.writerows(rows)
    print(f"已修正 {fixed} 行并写回 {CSV_PATH}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
