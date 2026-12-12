"""Print the results table of experiment 49 from the result TSVs of run.sh.

uv run experiments/49_soft_fast/table.py OUT_DIR
"""
import csv
import math
import sys
from pathlib import Path

SETS = {"both": "new, with precedence and intervals", "plain": "`plain` with precedence and intervals",
        "judge_like": "`judge_like` with precedence and intervals", "dev": "dev with precedence and intervals",
        "holdout": "holdout with precedence and intervals", "mirror": "judge mirror with precedence and intervals",
        "mirror2": "second judge mirror with precedence and intervals"}
PARTS = {"precedence": 1, "intervals": 2}


def points(path):
    with open(path) as f:
        return {row["file"]: (float(row["points"]), row["n"]) for row in csv.DictReader(f, delimiter="\t")}


def row(label, group, base, new, keys):
    diffs = [new[key][0] - base[key][0] for key in keys]
    mean = sum(diffs) / len(diffs)
    error = math.sqrt(sum((d - mean) ** 2 for d in diffs) / max(len(diffs) - 1, 1) / len(diffs))
    level = sum(base[key][0] for key in keys) / len(keys)
    return f"| {label} | {group} | {len(keys)} | {level:.3f} | {mean:+.3f} ± {error:.3f} |"


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    out = Path(sys.argv[1])
    lines = ["| instances | group | count | points with the soft part off | difference for each instance ± standard error |",
             "|:--|:--|--:|--:|--:|"]
    every_base, every_new = {}, {}
    for name, label in SETS.items():
        base, new = points(out / f"off_mean_{name}.tsv"), points(out / f"on_mean_{name}.tsv")
        every_base.update(base), every_new.update(new)
        lines.append(row(label, "all", base, new, list(base)))
        if name == "mirror2":
            lines.append(row(label, "uniform-chains-pin10-edge", base, new, [k for k in base if "_uniform-chains-pin10-edge_" in k]))
        if name != "both":
            continue
        for part, at in PARTS.items():
            for value in dict.fromkeys(key.split("_")[1].split("-")[at] for key in base):
                lines.append(row(label, f"{part}: {value}", base, new, [k for k in base if k.split("_")[1].split("-")[at] == value]))
        for n in sorted({v[1] for v in base.values()}, key=int):
            lines.append(row(label, f"{n} agents", base, new, [k for k in base if base[k][1] == n]))
    lines.append(row("all of these sets", "all", every_base, every_new, list(every_base)))
    print("\n".join(lines))
    return 0


if __name__ == "__main__":
    sys.exit(main())
