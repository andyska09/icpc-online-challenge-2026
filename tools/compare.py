"""Compare two result TSVs of tools/evaluate.py on the instances that both hold: mean difference and its standard error.

uv run tools/compare.py BASE_TSV NEW_TSV [family|shape|precedence|intervals|budget|n]

The third argument names the groups. Without it, a group is a family. shape, precedence, intervals and budget are
the four parts of the variant in the name of an instance.
"""
import csv
import math
import sys
from collections import defaultdict

PARTS = ["shape", "precedence", "intervals", "budget"]


def read(path):
    with open(path) as f:
        return {row["file"]: row for row in csv.DictReader(f, delimiter="\t")}


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    base, new = read(sys.argv[1]), read(sys.argv[2])
    by = sys.argv[3] if len(sys.argv) > 3 else "family"
    diffs = defaultdict(list)
    for name, row in base.items():
        if name not in new:
            continue
        diff = float(new[name]["points"]) - float(row["points"])
        group = name.split("_")[1].split("-")[PARTS.index(by)] if by in PARTS else row[by]
        diffs[group].append(diff)
        diffs["all"].append(diff)
    print(f"{by}\tcount\tmean difference\tstandard error\tratio")
    for group, values in diffs.items():
        mean = sum(values) / len(values)
        error = math.sqrt(sum((v - mean) ** 2 for v in values) / max(len(values) - 1, 1) / len(values))
        print(f"{group}\t{len(values)}\t{mean:+.4f}\t{error:.4f}\t{mean / error if error else float('inf'):+.1f}")


main()
