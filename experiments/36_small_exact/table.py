"""Print the results table of 36_small_exact: one row for each kind, then one row for each size.

uv run experiments/36_small_exact/table.py OUT_DIR

It reads OUT_DIR/instances/manifest.tsv and, for each instance, OUT_DIR/exact/NAME.txt, the scores of
OUT_DIR/exact/NAME.out and of OUT_DIR/solver/NAME.out by the organizers' scorer (NAME.score).
"""
import csv
import math
import sys
from collections import defaultdict
from pathlib import Path

LOSS = 1e-6


def fields(path):
    return dict(line.split(": ", 1) for line in Path(path).read_text().splitlines() if ": " in line)


def terms(score, q):
    cost, budget = (int(x) for x in score["cost"].split(" / "))
    return {
        "gain": math.log(q + float(score["gain"])),
        "risk": -0.002 * float(score["risk"]),
        "cost": -cost / budget,
    }, cost, budget


def instance(out, row):
    name = Path(row["file"]).stem
    exact = fields(out / "exact" / f"{name}.txt")
    best, solver = fields(out / "exact" / f"{name}.score"), fields(out / "solver" / f"{name}.score")
    q = float(exact["q"])
    best_terms, cost, budget = terms(best, q)
    best_points, solver_points = float(best["points"]), float(solver["points"])
    result = {
        "name": name,
        "kind": row["variant"],
        "n": int(row["N"]),
        "proven": exact["proven"] == "yes",
        "nb_proven": exact["nb_proven"] == "yes",
        "below": best_points - solver_points > LOSS,
        "above": solver_points - best_points > LOSS,
        "loss": 100 * (1 - solver_points / best_points),
        "split": {key: 0.0 for key in best_terms},
        "binds": cost >= 0.999 * budget,
        "give_cost": 100 * (1 - math.exp(-(cost - int(exact["least_cost"])) / budget)),
        "give_nb": 100 * (1 - math.exp(float(exact["nb_best"]) - float(exact["nb_max"]))),
    }
    if result["below"] and solver["valid"] == "yes":
        solver_terms, _, _ = terms(solver, q)
        result["split"] = {key: best_terms[key] - solver_terms[key] for key in best_terms}
    return result


def row_of(label, group):
    below = [r for r in group if r["below"]]
    total = sum(sum(r["split"].values()) for r in below)
    split = " / ".join(f"{100 * sum(r['split'][k] for r in below) / total:.0f}" for k in ("gain", "risk", "cost")) \
        if total > 0 else "-"
    return "| " + " | ".join([
        label,
        str(len(group)),
        str(sum(r["proven"] for r in group)),
        str(len(below)),
        f"{max(r['loss'] for r in below):.3f}" if below else "0",
        split,
        f"{sum(r['give_cost'] for r in group) / len(group):.2f}",
        f"{sum(r['give_nb'] for r in group) / len(group):.2f}",
    ]) + " |"


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    out = Path(sys.argv[1])
    with open(out / "instances" / "manifest.tsv") as f:
        rows = [instance(out, row) for row in csv.DictReader(f, delimiter="\t")]
    by_kind, by_size = defaultdict(list), defaultdict(list)
    for r in rows:
        by_kind[r["kind"]].append(r)
        by_size[r["n"]].append(r)
    print("| kind | instances | proven best | solver below best | largest solver loss, % | solver loss in gain / risk / Cost, % "
          "| best order gives up in Cost, % | best order gives up in gain and risk, % |")
    print("|:--|--:|--:|--:|--:|--:|--:|--:|")
    for kind in sorted(by_kind):
        print(row_of(f"`{kind}`", by_kind[kind]))
    for n in sorted(by_size):
        print(row_of(f"all, N = {n}", by_size[n]))
    print(row_of("all", rows))
    print()
    print(f"budget binds at the best order (Cost >= 0.999 B): {sum(r['binds'] for r in rows)} of {len(rows)}")
    print(f"best gain and risk proven: {sum(r['nb_proven'] for r in rows)} of {len(rows)}")
    print(f"solver above the best order: {sum(r['above'] for r in rows)}")
    for r in rows:
        if not r["proven"] or r["below"] or r["above"]:
            print(f"{r['name']}\tproven {r['proven']}\tsolver loss {r['loss']:.6f} %")


if __name__ == "__main__":
    sys.exit(main())
