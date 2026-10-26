# 逐像素对比两张离屏渲染的 RAW（BGRA, kline.exe --dump 产出 .png.raw）
# 用法: python _tools/compare_shots.py a.png.raw b.png.raw
import sys
import os


def load_raw(path):
    with open(path, "rb") as fp:
        return fp.read()


def main():
    if len(sys.argv) != 3:
        print("usage: compare_shots.py <a.raw> <b.raw>")
        return 2

    path_a, path_b = sys.argv[1], sys.argv[2]
    for path in (path_a, path_b):
        if not os.path.isfile(path):
            print("[ERROR] 文件不存在: %s" % path)
            return 2

    data_a = load_raw(path_a)
    data_b = load_raw(path_b)
    if len(data_a) != len(data_b):
        print("[FAIL] 尺寸不同: %d vs %d 字节" % (len(data_a), len(data_b)))
        return 1

    width = 1280
    height = len(data_a) // (width * 4)
    total_pixels = len(data_a) // 4

    diff_pixels = 0
    max_channel_diff = 0
    first_diff_at = None
    diff_bbox = [width, height, -1, -1]

    for index in range(total_pixels):
        base = index * 4
        if data_a[base:base + 4] == data_b[base:base + 4]:
            continue
        diff_pixels += 1
        if first_diff_at is None:
            first_diff_at = index
        px = index % width
        py = index // width
        for channel in range(4):
            delta = abs(data_a[base + channel] - data_b[base + channel])
            if delta > max_channel_diff:
                max_channel_diff = delta
        if px < diff_bbox[0]:
            diff_bbox[0] = px
        if py < diff_bbox[1]:
            diff_bbox[1] = py
        if px > diff_bbox[2]:
            diff_bbox[2] = px
        if py > diff_bbox[3]:
            diff_bbox[3] = py

    print("尺寸: %dx%d  像素总数: %d" % (width, height, total_pixels))
    if diff_pixels == 0:
        print("[PASS] 逐像素完全一致（0 差异）")
        return 0

    ratio = diff_pixels * 100.0 / total_pixels
    print("[DIFF] 差异像素: %d (%.4f%%)  最大通道差: %d" % (diff_pixels, ratio, max_channel_diff))
    print("       首个差异像素索引: %s" % first_diff_at)
    print("       差异包围盒: x[%d..%d] y[%d..%d]" % (diff_bbox[0], diff_bbox[2], diff_bbox[1], diff_bbox[3]))
    return 1


if __name__ == "__main__":
    sys.exit(main())
