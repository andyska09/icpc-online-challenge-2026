"""Print the results table of experiment 50 from the result TSVs, drag counts and room counts of run.sh.

uv run experiments/50_drag_moves/table.py OUT_DIR
"""
import csv
import math
import sys
from collections import defaultdict
from pathlib import Path

SCREEN = ["prec_plain", "prec_judge_like"]
FULL = [("`plain`", "prec_plain"), ("`judge_like`", "prec_judge_like"), ("dev", "prec_dev"), ("holdout", "prec_holdout"),
        ("`mirror`", "prec_mirror"), ("`mirror2`", "prec_mirror2")]
CHAINS = "uniform-chains-pin10-edge"


def points(out, name, sets):
    rows = {}
    for s in sets:
        path = out / f"{name}_{s}.tsv"
        if path.exists():
            with open(path) as f:
                rows.update({f"{s}/{row['file']}": float(row["points"]) for row in csv.DictReader(f, delimiter="\t")})
    return rows


def per_file(path, first, last):
    if not path.exists():
        return {}
    found = {}
    for line in path.read_text().splitlines():
        parts = line.split()
        found[Path(parts[0]).name] = [int(parts[k]) for k in range(first, last)]
    return found


def kind(key):
    parts = key.split("/")[-1].split("_")[1].split("-")
    return f"{parts[1]} precedence, {parts[2]} intervals"


def stats(base, new, keys):
    diffs = [new[key] - base[key] for key in keys]
    mean = sum(diffs) / len(diffs)
    error = math.sqrt(sum((d - mean) ** 2 for d in diffs) / max(len(diffs) - 1, 1) / len(diffs))
    return f"{len(keys)} | {sum(base[key] for key in keys) / len(keys):.3f} | {mean:+.3f} ± {error:.3f}"


def drag_cells(found, keys):
    sums = [0, 0, 0, 0]
    for key in keys:
        for k, v in enumerate(found.get(key.split("/")[-1], [0, 0, 0, 0])):
            sums[k] += v
    if not sums[0]:
        return " | | | "
    return f"{sums[0] / len(keys) / 1000:.0f} | {100 * sums[1] / sums[0]:.2f} | {100 * sums[2] / sums[0]:.2f} | {sums[3] / len(keys):.1f}"


def room_cells(room, keys):
    got = [room[key.split("/")[-1]] for key in keys if key.split("/")[-1] in room]
    if not got:
        return " | | "
    return " | ".join(f"{sum(g[k] for g in got) / len(got):.2f}" for k in range(3))

def mean_of(out, names, sets):
    runs = [points(out, name, sets) for name in names]
    runs = [run for run in runs if run]
    if not runs:
        return {}
    return {key: sum(run[key] for run in runs) / len(runs) for key in runs[0] if all(key in run for run in runs)}


def by_file(rows):
    return {key.split("/")[-1]: value for key, value in rows.items()}


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    out = Path(sys.argv[1])
    room = per_file(out / "room.tsv", 1, 4)
    share, reach, best_target = (out / "best_variant.txt").read_text().split()
    target = "random" if best_target == "0" else "best"
    winner = f"s{share}_r{reach}" + ("" if best_target == "0" else "_b")
    lines = ["| share of the drag among the run moves of one agent in % | longest distance | target | time limit | instances with precedence | count | points of the best solver | difference for each instance ± standard error | drags tried in thousands for each instance | pass the test in % of tried | applied in % of tried | applied after half the time, for each instance | at the end of the best solver at 2 s, for each instance: single moves past a successor or predecessor that gain | drags that gain | moves that gain with the carried agents up to 16 places after the moved agent |",
             "|--:|--:|:--|--:|:--|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|"]
    base, first, second = points(out, "bm", SCREEN), points(out, "base", SCREEN), points(out, "base2", SCREEN)
    keys = sorted(base)
    lines.append(f"| 0 | | | 2 s | `plain` and `judge_like`, second run of the best solver against the first | {stats(first, second, keys)} | | | | | {room_cells(room, keys)} |")
    for suffix, rule in [("", "random"), ("_b", "best")]:
        for s in [10, 30, 60]:
            for r in [16, 64]:
                name = f"s{s}_r{r}{suffix}"
                found = per_file(out / f"counts_{name}.tsv", 2, 6)
                lines.append(f"| {s} | {r} | {rule} | 2 s | `plain` and `judge_like` | {stats(base, points(out, name, SCREEN), keys)} | {drag_cells(found, keys)} | | | |")
    new, found = points(out, winner, SCREEN), per_file(out / f"counts_{winner}.tsv", 2, 6)
    groups = defaultdict(list)
    for key in keys:
        groups[kind(key)].append(key)
    for group, members in sorted(groups.items()):
        lines.append(f"| {share} | {reach} | {target} | 2 s | {group} | {stats(base, new, members)} | {drag_cells(found, members)} | {room_cells(room, members)} |")

    def row(label, best, drag, members):
        lines.append(f"| {share} | {reach} | {target} | 4.3 s | {label} | {stats(best, drag, members)} | | | | | | | |")

    two = (["best43", "best43b"], ["drag43", "drag43b"])
    for label, s in FULL:
        best, drag = mean_of(out, two[0], [s]), mean_of(out, two[1], [s])
        if best and drag:
            row(f"{label}, mean of two runs", best, drag, sorted(set(best) & set(drag)))
    sets = [s for _, s in FULL[:5]]
    best, drag = mean_of(out, two[0], sets), mean_of(out, two[1], sets)
    if best and drag:
        row("`plain`, `judge_like`, dev, holdout and `mirror`, mean of two runs", best, drag, sorted(set(best) & set(drag)))
    extra = [f"c{k}" for k in range(1, 5)]
    six = [by_file(points(out, name, ["prec_mirror2"])) for name in two[0]] + [by_file(points(out, f"best43{c}", ["chains12"])) for c in extra]
    sixd = [by_file(points(out, name, ["prec_mirror2"])) for name in two[1]] + [by_file(points(out, f"drag43{c}", ["chains12"])) for c in extra]
    chains = sorted(key for key in six[-1] if CHAINS in key) if six[-1] else []
    if chains and all(chains[0] in run for run in six + sixd):
        best = {key: sum(run[key] for run in six) / len(six) for key in chains}
        drag = {key: sum(run[key] for run in sixd) / len(sixd) for key in chains}
        row(f"`mirror2`, the 12 instances {CHAINS} with 400 agents, mean of six runs", best, drag, chains)
    return lines


if __name__ == "__main__":
    print("\n".join(main()))
