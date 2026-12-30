"""Regenerate raw and median timings. Requires only Python 3 and bin/matrix.exe."""
import csv
import io
import statistics
import subprocess
from pathlib import Path

here = Path(__file__).resolve().parent
exe = here.parent / "bin" / "matrix.exe"
methods = ["serial", "loop", "recursive", "two_phase"]
groups = [(n, 8, 64) for n in (16, 32, 64, 128, 256, 512, 1024)]
groups += [(512, p, 64) for p in (1, 2, 4, 12)]
groups += [(512, 8, b) for b in (16, 32, 128, 256)]
groups += [(n, 8, 1) for n in (16, 32, 64)]
groups.append((1024, 1, 64))
trials = 7

def measure(groups):
    raw, summary = [], []
    for n, p, b in groups:
        args = [exe, str(n), str(p), str(b), str(trials)]
        rows = list(csv.DictReader(io.StringIO(subprocess.check_output(args, text=True))))
        medians = []
        for name in methods:
            times = [float(row["ms"]) for row in rows if row["method"] == name]
            assert len(times) == trials and min(times) > 0
            medians.append(f"{statistics.median(times):.6f}")
        raw.extend(rows)
        summary.append([n, p, b, *medians])
        print(*summary[-1], flush=True)
    return raw, summary

def main():
    subprocess.run([exe, "--check"], check=True)
    raw, summary = measure(groups)
    with (here / "raw.csv").open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=raw[0].keys())
        writer.writeheader()
        writer.writerows(raw)
    with (here / "results.csv").open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["n", "threads", "cutoff", *methods])
        writer.writerows(summary)

if __name__ == "__main__":
    main()
