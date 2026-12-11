"""For each kind of instance: how much the points differ between random seeds, next to the gain of a long run.

uv run experiments/23_seed_spread/spread.py MANIFEST LONG_TSV SEED_TSV...
"""
import csv
import statistics
import sys
from collections import defaultdict


def read(path):
    with open(path) as f:
        return {row["file"]: row for row in csv.DictReader(f, delimiter="\t")}


def main():
    if len(sys.argv) < 5:
        sys.exit(__doc__)
    manifest, long = read(sys.argv[1]), read(sys.argv[2])
    runs = [read(path) for path in sys.argv[3:]]
    cells = defaultdict(list)
    for name, row in manifest.items():
        points = [float(run[name]["points"]) for run in runs]
        mean = statistics.mean(points)
        cells[row["variant"], int(row["N"])].append(
            (100 * statistics.stdev(points) / mean, 100 * (max(points) - mean) / mean, 100 * (float(long[name]["points"]) - mean) / mean)
        )
    sizes = sorted({n for _, n in cells})
    kinds = list(dict.fromkeys(kind for kind, _ in cells))
    columns = [f"{what} at {n}" for what in ("spread in %", "best seed in %", "long run in %") for n in sizes]
    print("| kind | " + " | ".join(columns) + " |")
    print("|:--|" + "--:|" * len(columns))
    for kind in kinds:
        parts = [f"{statistics.mean(cell[k] for cell in cells[kind, n]):+.2f}" for k in range(3) for n in sizes]
        print(f"| {kind} | " + " | ".join(parts) + " |")


main()
