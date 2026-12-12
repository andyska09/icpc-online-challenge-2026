"""Print the results table of experiment 47 from the result TSVs of run.sh.

uv run experiments/47_soft_walls/table.py OUT_DIR
"""
import csv
import math
import sys
from pathlib import Path


def points(out, name, sets):
    rows = {}
    for s in sets:
        with open(out / f"{name}_{s}.tsv") as f:
            rows.update({f"{s}/{row['file']}": (float(row["points"]), int(row["n"])) for row in csv.DictReader(f, delimiter="\t")})
    return rows


def mean_of(*runs):
    return {key: (sum(run[key][0] for run in runs) / len(runs), runs[0][key][1]) for key in runs[0]}


def cell(base, new, n=None):
    keys = [key for key in base if n is None or base[key][1] == n]
    diffs = [new[key][0] - base[key][0] for key in keys]
    mean = sum(diffs) / len(diffs)
    error = math.sqrt(sum((d - mean) ** 2 for d in diffs) / (len(diffs) - 1) / len(diffs))
    return len(keys), sum(base[key][0] for key in keys) / len(keys), mean, error


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    out = Path(sys.argv[1])
    walls, prec = ["walls_plain", "walls_judge_like"], ["prec_plain", "prec_judge_like"]
    rule = {"0": "rises with the time", "1": "adapts to the share of valid orders"}
    lines = ["| constraints that may break | rule of the price | share of the time with a price | time limit | instances | count | points of the best solver | difference for each instance ± standard error |",
             "|:--|:--|--:|--:|:--|--:|--:|--:|"]

    def row(what, price, share, time, label, base, new, n=None):
        count, level, mean, error = cell(base, new, n)
        lines.append(f"| {what} | {price} | {share} | {time} | {label} | {count} | {level:.3f} | {mean:+.3f} ± {error:.3f} |")
        return mean, error

    base = points(out, "bm", walls)
    for p in "01":
        for share in (50, 75, 90):
            row("intervals", rule[p], f"{share} %", "2 s", "`plain` and `judge_like` with intervals", base, points(out, f"a_p{p}_s{share}", walls))
    for sets, label in ((walls, "`plain` and `judge_like` with intervals"), (prec, "`plain` and `judge_like` with precedence only")):
        for p in "01":
            row("intervals and precedence", rule[p], "50 %", "2 s", label, points(out, "bm", sets), points(out, f"b_p{p}_s50", sets))
    row("intervals, also where the pins are the only constraint, in place of the two stages", rule["1"], "50 %", "2 s", "`pins`",
        points(out, "bm", ["pins"]), points(out, "a_p1_s50_pins", ["pins"]))
    for s, label in (("walls_plain", "`plain` with intervals"), ("walls_judge_like", "`judge_like` with intervals"),
                     ("walls_dev", "dev with intervals"), ("walls_holdout", "holdout with intervals")):
        best = mean_of(points(out, "best43", [s]), points(out, "best43b", [s]))
        row("intervals", rule["1"], "50 %", "4.3 s", label, best, mean_of(points(out, "soft43", [s]), points(out, "soft43b", [s])))
    best = mean_of(points(out, "best43", ["walls_plain"]), points(out, "best43b", ["walls_plain"]))
    soft = mean_of(points(out, "soft43", ["walls_plain"]), points(out, "soft43b", ["walls_plain"]))
    gain, _ = row("intervals", rule["1"], "50 %", "4.3 s", "`plain` with intervals, 500 agents", best, soft, 500)
    long = {key.replace("c500_plain", "walls_plain"): value for key, value in points(out, "best30", ["c500_plain"]).items()}
    gap, _ = row("none: the best solver", "", "", "30 s", "`plain` with intervals, 500 agents", {key: best[key] for key in long}, long)
    print("\n".join(lines))
    print(f"\nshare of the gain of 30 s that the soft walls give at 4.3 s on 500 agents: {100 * gain / gap:.0f} %")
    return 0


if __name__ == "__main__":
    sys.exit(main())
