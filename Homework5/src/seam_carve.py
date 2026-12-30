import argparse
import time
from pathlib import Path

import numpy as np
from PIL import Image


def energy(image):
    """用相邻像素的 RGB 平方差计算每个像素的删除代价。"""
    pixels = image.astype(np.int32)
    left = np.concatenate((pixels[:, :1], pixels[:, :-1]), axis=1)
    right = np.concatenate((pixels[:, 1:], pixels[:, -1:]), axis=1)
    up = np.concatenate((pixels[:1], pixels[:-1]), axis=0)
    down = np.concatenate((pixels[1:], pixels[-1:]), axis=0)
    dx = right - left
    dy = down - up
    return np.sum(dx * dx + dy * dy, axis=2, dtype=np.int64)


def minimum_vertical_seam(cost):
    """返回总代价最小的纵向接缝及其代价。"""
    height, width = cost.shape
    cumulative = cost[0].copy()
    parents = np.empty((height, width), dtype=np.int32)
    columns = np.arange(width)
    for row in range(1, height):
        previous = np.stack((
            np.pad(cumulative[:-1], (1, 0), constant_values=np.iinfo(np.int64).max),
            cumulative,
            np.pad(cumulative[1:], (0, 1), constant_values=np.iinfo(np.int64).max),
        ))
        choices = np.argmin(previous, axis=0) - 1
        parents[row] = columns + choices
        cumulative = cost[row] + previous[choices + 1, columns]
    seam = np.empty(height, dtype=np.int32)
    seam[-1] = int(np.argmin(cumulative))
    total = int(cumulative[seam[-1]])
    for row in range(height - 1, 0, -1):
        seam[row - 1] = parents[row, seam[row]]
    return seam, total


def remove_vertical_seam(image, seam):
    height, width, channels = image.shape
    assert width > 1
    assert seam.shape == (height,)
    assert np.all((0 <= seam) & (seam < width))
    assert np.all(np.abs(np.diff(seam)) <= 1)
    keep = np.arange(width)[None, :] != seam[:, None]
    return image[keep].reshape(height, width - 1, channels)


def carve(image, target_width, target_height, progress=None):
    height, width, _ = image.shape
    if not 1 <= target_width <= width or not 1 <= target_height <= height:
        raise ValueError("目标宽高必须为正数，且不能超过原图尺寸")
    result = image.copy()
    durations = []
    for direction, count in (("vertical", width - target_width),
                             ("horizontal", height - target_height)):
        for index in range(count):
            start = time.perf_counter()
            working = result if direction == "vertical" else np.transpose(result, (1, 0, 2))
            seam, seam_cost = minimum_vertical_seam(energy(working))
            working = remove_vertical_seam(working, seam)
            result = working if direction == "vertical" else np.transpose(working, (1, 0, 2))
            elapsed = time.perf_counter() - start
            durations.append((direction, elapsed, seam_cost))
            if progress:
                progress(direction, index + 1, count, elapsed)
    return result, durations


def main():
    parser = argparse.ArgumentParser(description="用动态规划接缝删除缩小 RGB 图像")
    parser.add_argument("input", type=Path, help="输入图片路径")
    parser.add_argument("output", type=Path, help="输出图片路径")
    parser.add_argument("--width", type=int, required=True, help="目标宽度，单位为像素")
    parser.add_argument("--height", type=int, required=True, help="目标高度，单位为像素")
    args = parser.parse_args()
    with Image.open(args.input) as source:
        image = np.asarray(source.convert("RGB"))
    start = time.perf_counter()
    result, durations = carve(image, args.width, args.height)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(result).save(args.output)
    print(f"{image.shape[1]}x{image.shape[0]} -> {args.width}x{args.height}")
    print(f"接缝数: {len(durations)}, 总耗时: {time.perf_counter() - start:.3f} s")
    print(f"输出: {args.output}")


if __name__ == "__main__":
    main()
