"""Print the results table of experiment 52 from the result TSVs of run.sh, or the arguments of the best soft variant.

uv run experiments/52_soft_budget/table.py OUT_DIR table
uv run experiments/52_soft_budget/table.py OUT_DIR winner
"""
import csv
import math
import sys
from pathlib import Path

SETS = ["plain", "judge_like", "mirror", "dev", "holdout"]
SETS43 = SETS + ["mirror2"]
SHOWN = {"plain": "`plain`", "judge_like": "`judge_like`", "mirror": "`mirror`", "dev": "dev", "holdout": "holdout", "mirror2": "`mirror2`"}
KINDS = ["loose", "mid", "edge", "tight", "exact"]
VARIANTS = [(share, limit) for share in (25, 50, 75) for limit in ("1.02", "1.2")]


def kind(file):
    return file.split("_")[1].split("-")[3]


def read(out, name, sets=SETS):
    rows = {}
    for s in sets:
        with open(out / f"{name}_{s}.tsv") as f:
            rows.update({(s, row["file"]): row for row in csv.DictReader(f, delimiter="\t")})
    return rows


def read_counts(out, name, sets=SETS):
    rows = {}
    for s in sets:
        with open(out / f"count_{name}_{s}.tsv") as f:
            for line in f:
                file, refused, taken, over = line.split()
                rows[(s, file)] = (int(refused), int(taken), int(over))
    return rows


def mean_points(*runs):
    return {key: sum(float(run[key]["points"]) for run in runs) / len(runs) for key in runs[0]}


def diff(base, new, keys):
    if not keys:
        return ""
    d = [new[k] - base[k] for k in keys]
    mean = sum(d) / len(d)
    if len(d) == 1:
        return f"{mean:+.3f}"
    error = math.sqrt(sum((x - mean) ** 2 for x in d) / (len(d) - 1) / len(d))
    return f"{mean:+.3f} ± {error:.3f}"


def screen(out):
    base = mean_points(read(out, "off"), read(out, "off2"))
    result = []
    for share, limit in VARIANTS:
        name = f"s{share}_l{limit}"
        new, acts = mean_points(read(out, name)), read_counts(out, name)
        keys = list(base)
        result.append((share, limit, keys, [k for k in keys if acts[k][2]], base, new))
    return result


def winner(out):
    best = max(screen(out), key=lambda v: sum(v[5][k] - v[4][k] for k in v[3]))
    print(best[0], best[1])


def table(out):
    lines = ["| time limit | share of the time with the soft budget | limit on the Cost | instances | budget kind | count "
             "| final Cost ≥ 0.999 B, soft off | moves that the budget refuses, soft off: instances / for each taken move "
             "| instances where the soft budget acts | points, soft off | difference for each instance ± standard error "
             "| difference where the soft budget acts ± standard error |",
             "|--:|--:|--:|:--|:--|--:|--:|--:|--:|--:|--:|--:|"]
    for share, limit, keys, acting, base, new in screen(out):
        level = sum(base[k] for k in keys) / len(keys)
        lines.append(f"| 2 s | {share} % | {limit} B | all five sets | all | {len(keys)} | | | {len(acting)} | {level:.3f} "
                     f"| {diff(base, new, keys)} | {diff(base, new, acting)} |")
    share, limit = (out / "winner.txt").read_text().split()
    off = [read(out, "off43", SETS43), read(out, "off43b", SETS43)]
    base, new = mean_points(*off), mean_points(read(out, "on43", SETS43), read(out, "on43b", SETS43))
    refused, acts = read_counts(out, "off43", SETS43), read_counts(out, "on43", SETS43)
    five = [k for k in base if k[0] in SETS]
    groups = [(SHOWN[s], "all", [k for k in base if k[0] == s]) for s in SETS43]
    groups.append(("`mirror2`, uniform-chains-pin10-edge", "edge", [k for k in base if k[0] == "mirror2" and "-pin10-" in k[1]]))
    groups += [("all five sets", b, [k for k in five if kind(k[1]) == b]) for b in KINDS]
    groups.append(("all five sets", "all", five))
    for label, budget, keys in groups:
        at_wall = sum(float(run[k]["cost_over_budget"]) >= 0.999 for run in off for k in keys) / (2 * len(keys))
        hit = sum(refused[k][0] > 0 for k in keys) / len(keys)
        rate = sum(refused[k][0] for k in keys) / max(sum(refused[k][1] for k in keys), 1)
        acting = [k for k in keys if acts[k][2]]
        level = sum(base[k] for k in keys) / len(keys)
        lines.append(f"| 4.3 s | {share} % | {limit} B | {label} | {budget} | {len(keys)} | {100 * at_wall:.1f} % "
                     f"| {100 * hit:.1f} % / {100 * rate:.3f} % | {len(acting)} | {level:.3f} | {diff(base, new, keys)} "
                     f"| {diff(base, new, acting)} |")
    print("\n".join(lines))


def main():
    if len(sys.argv) != 3 or sys.argv[2] not in ("table", "winner"):
        sys.exit(__doc__)
    out = Path(sys.argv[1])
    (winner if sys.argv[2] == "winner" else table)(out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
