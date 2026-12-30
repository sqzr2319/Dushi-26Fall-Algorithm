import csv
import statistics
import sys
import time
from pathlib import Path

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from seam_carve import carve


def pattern(height, width):
    y, x = np.indices((height, width))
    return np.stack(((3 * x + y) % 256, (x + 2 * y) % 256,
                     ((x // 8 + y // 8) % 2) * 190 + 30), axis=2).astype(np.uint8)


def main():
    root = Path(__file__).resolve().parent
    data = root / "data"
    data.mkdir(exist_ok=True)
    Image.fromarray(pattern(160, 240)).save(data / "sample.png")
    image = np.asarray(Image.open(data / "sample.png").convert("RGB"))
    result, _ = carve(image, 180, 120)
    Image.fromarray(result).save(data / "sample_carved.png")
    rows = []
    for size in (64, 128, 256, 512):
        source = pattern(size, size)
        for removed in (1, size // 8):
            samples = []
            for _ in range(3):
                start = time.perf_counter()
                output, steps = carve(source, size - removed, size)
                samples.append(time.perf_counter() - start)
                assert output.shape == (size, size - removed, 3)
                assert len(steps) == removed
            rows.append((size, removed, *samples, statistics.median(samples)))
            print(size, removed, f"{rows[-1][-1]:.6f}")
    with (data / "timing.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.writer(stream)
        writer.writerow(("size", "removed", "run1_s", "run2_s", "run3_s", "median_s"))
        writer.writerows(rows)


if __name__ == "__main__":
    main()
