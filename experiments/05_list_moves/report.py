import csv
import math
import sys
from collections import defaultdict
from pathlib import Path

NAMES = {
    "plain": "none (plain search)",
    "range": "valid range",
    "fixed": "lists, fixed share",
    "adapt": "lists, adapting share",
    "nocost": "lists, adapting share, no cost penalty",
}
FAMILIES = ["gain", "cost", "risk", "mixed"]


def read(path):
    with open(path) as f:
        return {row["file"]: row for row in csv.DictReader(f, delimiter="\t")}


def mean_error(values):
    mean = sum(values) / len(values)
    error = math.sqrt(sum((v - mean) ** 2 for v in values) / max(len(values) - 1, 1) / len(values))
    return mean, error


def instance_variant(name):
    return name.split("_")[1]


def main():
    runs = Path(sys.argv[1])
    results = {name: read(runs / f"{name}.tsv") for name in NAMES if (runs / f"{name}.tsv").exists()}
    base = results["plain"]
    print("| search | gain | cost | risk | mixed | all | difference to plain ± standard error | runs with 0 points | longest run (s) |")
    print("|:--|--:|--:|--:|--:|--:|--:|--:|--:|")
    for name, rows in results.items():
        cells = [f"{mean_error([float(r['points']) for r in rows.values() if r['family'] == f])[0]:.3f}" for f in FAMILIES]
        cells.append(f"{mean_error([float(r['points']) for r in rows.values()])[0]:.3f}")
        if name == "plain":
            cells.append("")
        else:
            mean, error = mean_error([float(rows[k]["points"]) - float(base[k]["points"]) for k in base])
            cells.append(f"{mean:+.3f} ± {error:.3f}")
        cells.append(str(sum(float(r["points"]) == 0 for r in rows.values())))
        cells.append(f"{max(float(r['seconds']) for r in rows.values()):.2f}")
        print(f"| {NAMES[name]} | " + " | ".join(cells) + " |")
    if len(sys.argv) < 3:
        return
    rows = results[sys.argv[2]]
    for title, key in [("instance variant", lambda r: f"{r['family']} {instance_variant(r['file'])}"), ("N", lambda r: int(r["n"]))]:
        groups = defaultdict(list)
        for k, r in rows.items():
            groups[key(r)].append((float(r["points"]), float(r["points"]) - float(base[k]["points"])))
        print(f"\n{title}\tcount\tpoints\tdifference\tstandard error")
        for group in sorted(groups, key=lambda g: mean_error([d for _, d in groups[g]])[0] if title != "N" else g):
            mean, error = mean_error([d for _, d in groups[group]])
            print(f"{group}\t{len(groups[group])}\t{sum(p for p, _ in groups[group]) / len(groups[group]):.3f}\t{mean:+.3f}\t{error:.3f}")


main()
