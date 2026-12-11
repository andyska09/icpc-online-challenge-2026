"""For each kind of instance: how far the best solver is from the best value of the cost term alone and of the neighbour terms alone.

uv run experiments/25_loss_by_term/loss.py MANIFEST RESULT_TSV BOUNDS_TXT

A loss is a difference of the logarithm of the points, times 100, so it reads as a percent of the points.
"""
import csv
import math
import sys
from collections import defaultdict


def read(path):
    with open(path) as f:
        return {row["file"]: row for row in csv.DictReader(f, delimiter="\t")}


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    manifest, result = read(sys.argv[1]), read(sys.argv[2])
    cells = defaultdict(list)
    with open(sys.argv[3]) as f:
        for line in f:
            name, neighbour_bound, log_points_bound = line.split()
            neighbour_bound, log_points_bound = float(neighbour_bound), float(log_points_bound)
            row = result[name]
            cost = float(row["cost_over_budget"])
            neighbour = math.log(float(row["points"]) / 100) + cost
            least_cost = math.log(100) + neighbour_bound - log_points_bound
            cells[manifest[name]["variant"], int(manifest[name]["N"])].append((100 * (cost - least_cost), 100 * (neighbour_bound - neighbour)))
    sizes = sorted({n for _, n in cells})
    kinds = list(dict.fromkeys(kind for kind, _ in sorted(cells)))
    columns = [f"{what} at {n}" for what in ("loss in cost", "loss in gain and risk") for n in sizes]
    print("| kind | " + " | ".join(columns) + " |")
    print("|:--|" + "--:|" * len(columns))
    for kind in kinds:
        parts = [f"{sum(cell[k] for cell in cells[kind, n]) / len(cells[kind, n]):.1f}" for k in range(2) for n in sizes]
        print(f"| {kind} | " + " | ".join(parts) + " |")


main()
