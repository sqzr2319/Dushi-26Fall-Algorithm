import argparse
import csv
import math
import statistics
from collections import defaultdict
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


LABELS = {
    "insertion": "Insertion sort",
    "shell": "Shell sort",
    "quick": "Quicksort",
    "merge": "Merge sort",
    "radix": "Radix sort",
}
COLORS = {
    "insertion": "#d1495b",
    "shell": "#edae49",
    "quick": "#00798c",
    "merge": "#30638e",
    "radix": "#6a994e",
}
ORDER = ["insertion", "shell", "quick", "merge", "radix"]


def read_measurements(path):
    samples = defaultdict(list)
    statuses = {}
    with path.open("r", newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            key = (row["algorithm"], int(row["n"]))
            statuses[key] = row["status"]
            if row["status"] == "ok":
                samples[key].append(float(row["time_ms"]))
    medians = {key: statistics.median(values) for key, values in samples.items()}
    return medians, statuses


def write_summary(project, medians, statuses):
    data_dir = project / "experiments" / "data"
    sizes = sorted({n for _, n in statuses})
    with (data_dir / "summary.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.writer(stream)
        writer.writerow(["algorithm", "n", "median_ms", "status"])
        for algorithm in ORDER:
            for n in sizes:
                key = (algorithm, n)
                writer.writerow(
                    [algorithm, n, f"{medians[key]:.9f}" if key in medians else "",
                     statuses.get(key, "not_run")]
                )

    table = project / "report" / "figures" / "summary_table.tex"
    with table.open("w", encoding="utf-8") as stream:
        stream.write("\\begin{tabular}{r|rrrrr}\n\\toprule\n")
        stream.write("$n$ & 插入 & Shell & 快速 & 归并 & 基数 \\\\\n\\midrule\n")
        for n in sizes:
            cells = [f"$10^{{{int(math.log10(n))}}}$"]
            for algorithm in ORDER:
                value = medians.get((algorithm, n))
                if value is None:
                    cells.append("--")
                elif value < 0.001:
                    cells.append("$<0.001$")
                else:
                    cells.append(f"{value:.3g}")
            stream.write(" & ".join(cells) + " \\\\\n")
        stream.write("\\bottomrule\n\\end{tabular}\n")


def write_slope_table(project, medians):
    ranges = {
        "insertion": (100, 100000),
        "shell": (100, 10000000),
        "quick": (100, 100000000),
        "merge": (100, 100000000),
        "radix": (100, 100000000),
    }
    path = project / "report" / "figures" / "slope_table.tex"
    lines = [
        "\\begin{tabular}{lrrr}",
        "\\toprule",
        "算法 & 拟合范围 & 数据点数 & $\\alpha$ \\\\",
        "\\midrule",
    ]
    for algorithm in ORDER:
        low, high = ranges[algorithm]
        points = sorted(
            (n, t) for (name, n), t in medians.items()
            if name == algorithm and low <= n <= high
        )
        if len(points) >= 2:
            xs = [math.log(n) for n, _ in points]
            ys = [math.log(t) for _, t in points]
            xbar = statistics.mean(xs)
            ybar = statistics.mean(ys)
            alpha = sum((x - xbar) * (y - ybar) for x, y in zip(xs, ys))
            alpha /= sum((x - xbar) ** 2 for x in xs)
            measured_range = (
                f"$10^{{{int(math.log10(points[0][0]))}}}$--"
                f"$10^{{{int(math.log10(points[-1][0]))}}}$"
            )
            lines.append(
                f"{LABELS[algorithm]} & {measured_range} & {len(points)} & "
                f"{alpha:.2f} \\\\"
            )
            print(f"{algorithm}: log-log slope {alpha:.3f} on "
                  f"{points[0][0]}..{points[-1][0]} ({len(points)} points)")
        else:
            lines.append(f"{LABELS[algorithm]} & -- & {len(points)} & -- \\\\")
    lines.extend(["\\bottomrule", "\\end{tabular}"])
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def plot(project, medians):
    figure_dir = project / "report" / "figures"
    fig, ax = plt.subplots(figsize=(8.1, 4.8))
    for algorithm in ORDER:
        points = sorted(
            (n, t) for (name, n), t in medians.items()
            if name == algorithm and t > 0
        )
        if not points:
            continue
        xs, ys = zip(*points)
        ax.plot(xs, ys, marker="o", markersize=4, linewidth=1.7,
                label=LABELS[algorithm], color=COLORS[algorithm])
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel("Input size n")
    ax.set_ylabel("Median sorting time (ms)")
    ax.grid(True, which="both", color="#d8dee4", linewidth=0.55)
    ax.legend(frameon=False, ncol=2, loc="upper left")
    fig.tight_layout()
    fig.savefig(figure_dir / "sorting_runtime.pdf", bbox_inches="tight")
    fig.savefig(figure_dir / "sorting_runtime.png", dpi=180, bbox_inches="tight")
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--csv", required=True, type=Path)
    parser.add_argument("--project", required=True, type=Path)
    args = parser.parse_args()
    medians, statuses = read_measurements(args.csv)
    write_summary(args.project, medians, statuses)
    write_slope_table(args.project, medians)
    plot(args.project, medians)
    print(f"Summary and figures written under {args.project}")


if __name__ == "__main__":
    main()
