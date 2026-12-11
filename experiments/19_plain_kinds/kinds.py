"""For each kind of instance and each size: the points of the best solver, its gain over the old solver, and the gain of a long run.

uv run experiments/19_plain_kinds/kinds.py MANIFEST OLD_TSV BEST_TSV LONG_TSV
"""
import csv
import sys
from collections import defaultdict


def read(path):
    with open(path) as f:
        return {row["file"]: row for row in csv.DictReader(f, delimiter="\t")}


def mean(values):
    return sum(values) / len(values)


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    manifest, old, best, long = (read(path) for path in sys.argv[1:])
    cells = defaultdict(list)
    for name, row in manifest.items():
        a, b, c = (float(run[name]["points"]) for run in (old, best, long))
        cells[row["variant"], int(row["N"])].append((b, 100 * (b - a) / a, 100 * (c - b) / b))
    sizes = sorted({n for _, n in cells})
    kinds = list(dict.fromkeys(kind for kind, _ in cells))
    columns = [f"{what} at {n}" for what in ("points", "gain in %", "long run in %") for n in sizes]
    print("| kind | " + " | ".join(columns) + " |")
    print("|:--|" + "--:|" * len(columns))
    for kind in kinds:
        parts = [f"{mean([cell[k] for cell in cells[kind, n]]):{form}}" for k, form in enumerate((".1f", "+.2f", "+.2f")) for n in sizes]
        print(f"| {kind} | " + " | ".join(parts) + " |")


main()
