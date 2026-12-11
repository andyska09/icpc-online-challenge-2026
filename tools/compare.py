"""Compare two result TSVs of tools/evaluate.py on the instances that both hold: mean difference and its standard error.

uv run tools/compare.py BASE_TSV NEW_TSV
"""
import csv
import math
import sys
from collections import defaultdict


def read(path):
    with open(path) as f:
        return {row["file"]: row for row in csv.DictReader(f, delimiter="\t")}


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    base, new = read(sys.argv[1]), read(sys.argv[2])
    diffs = defaultdict(list)
    for name, row in base.items():
        if name not in new:
            continue
        diff = float(new[name]["points"]) - float(row["points"])
        diffs[row["family"]].append(diff)
        diffs["all"].append(diff)
    print("family\tcount\tmean difference\tstandard error\tratio")
    for family, values in diffs.items():
        mean = sum(values) / len(values)
        error = math.sqrt(sum((v - mean) ** 2 for v in values) / max(len(values) - 1, 1) / len(values))
        print(f"{family}\t{len(values)}\t{mean:+.4f}\t{error:.4f}\t{mean / error if error else float('inf'):+.1f}")


main()
