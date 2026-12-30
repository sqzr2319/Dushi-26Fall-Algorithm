import itertools
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from seam_carve import carve, minimum_vertical_seam, remove_vertical_seam


def brute_force(cost):
    height, width = cost.shape
    best = None
    for path in itertools.product(range(width), repeat=height):
        if all(abs(path[i] - path[i - 1]) <= 1 for i in range(1, height)):
            value = sum(int(cost[i, path[i]]) for i in range(height))
            if best is None or value < best:
                best = value
    return best


def main():
    rng = np.random.default_rng(20261021)
    for height in range(1, 6):
        for width in range(1, 5):
            for _ in range(20):
                cost = rng.integers(0, 100, size=(height, width), dtype=np.int64)
                seam, value = minimum_vertical_seam(cost)
                assert value == brute_force(cost)
                assert sum(int(cost[i, seam[i]]) for i in range(height)) == value
                assert np.all(np.abs(np.diff(seam)) <= 1)
    pixels = rng.integers(0, 256, size=(8, 10, 3), dtype=np.uint8)
    for target_width, target_height in ((10, 8), (1, 1), (7, 5)):
        result, steps = carve(pixels, target_width, target_height)
        assert result.shape == (target_height, target_width, 3)
        assert len(steps) == 10 - target_width + 8 - target_height
    seam = np.array([0, 1, 2])
    assert remove_vertical_seam(np.arange(27).reshape(3, 3, 3), seam).shape == (3, 2, 3)
    print("正确性测试通过")


if __name__ == "__main__":
    main()
