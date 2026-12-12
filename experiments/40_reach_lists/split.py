import csv
import math
import sys


def read(path):
    with open(path) as f:
        return {row["file"]: float(row["points"]) for row in csv.DictReader(f, delimiter="\t")}


def stats(values):
    mean = sum(values) / len(values)
    return mean, math.sqrt(sum((v - mean) ** 2 for v in values) / (len(values) - 1) / len(values))


out = sys.argv[1]
for variant in sys.argv[2:]:
    groups = {"precedence and full intervals": [], "pinned or mixed intervals": [], "the rest": []}
    for s in ["plain", "dev"]:
        base, new = read(f"{out}/off_mean_{s}.tsv"), read(f"{out}/{variant}_{s}.tsv")
        for name, points in base.items():
            _, precedence, intervals, _ = name.split("_")[1].split("-")
            key = "precedence and full intervals" if precedence != "none" and intervals == "full" else "pinned or mixed intervals" if intervals in ("pinned", "mixed") else "the rest"
            groups[key].append(new[name] - points)
    print(variant, "  ".join(f"{k} ({len(v)}): {stats(v)[0]:+.4f}±{stats(v)[1]:.4f}" for k, v in groups.items()))
