"""Print the table of experiment 44 from the results in OUT_DIR: the points with both parts off and on, by set and by part.

uv run experiments/44_combined/table.py OUT_DIR
"""
import csv
import math
import sys
from pathlib import Path

SETS = ["plain", "dev", "holdout", "pins"]
PARTS = {"stages": "the two stages act", "lists": "the reachable lists act", "none": "no part acts"}


def read(path):
    with open(path) as f:
        return {row["file"]: float(row["points"]) for row in csv.DictReader(f, delimiter="\t")}


def spread(values):
    mean = sum(values) / len(values)
    if len(values) < 2:
        return f"{mean:+.3f}"
    return f"{mean:+.3f} ± {math.sqrt(sum((v - mean) ** 2 for v in values) / (len(values) - 1) / len(values)):.3f}"


def main():
    if len(sys.argv) != 2 or sys.argv[1] == "--help":
        sys.exit(__doc__)
    out = Path(sys.argv[1])
    gate = dict(line.split("\t") for line in (out / "gates.tsv").read_text().splitlines())
    print("| instances | count | points, both parts off | points, both parts on | difference |")
    print("|:--|--:|--:|--:|--:|")
    for name in SETS:
        off_run, on_run = read(out / f"off_{name}.tsv"), read(out / f"on_{name}.tsv")
        groups = {part: [f for f in off_run if gate[f] == part] for part in PARTS}
        groups["all"] = list(off_run)
        for part, files in groups.items():
            if not files or (part == "all" and len(files) == max(len(groups[p]) for p in PARTS)):
                continue
            off, on = [off_run[f] for f in files], [on_run[f] for f in files]
            label = f"`{name}`, {PARTS[part]}" if part != "all" else f"`{name}`, all"
            print(f"| {label} | {len(files)} | {sum(off) / len(off):.3f} | {sum(on) / len(on):.3f} | {spread([b - a for a, b in zip(off, on)])} |")


main()
