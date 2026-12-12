"""For each kind and each set: the change of the points from a run of 4.3 s to a run of 30 s, in %.

uv run experiments/37_stuck_term/table.py MANIFEST RUN_DIR

RUN_DIR holds SET.tsv and SET_long.tsv for the sets full, arcs and cost.
After the table it prints, for each set, the facts of the runs and the 5 instances with the largest change.
"""
import csv
import statistics
import sys
from pathlib import Path

SETS = {"full": "all terms: 30 s against 4.3 s in %", "arcs": "only gain and risk", "cost": "only Cost"}
CLASSES = ("precedence only", "intervals only", "both")


def read(path):
    with open(path) as f:
        return {row["file"]: row for row in csv.DictReader(f, delimiter="\t")}


def kind_class(variant):
    _, prec, win, _ = variant.split("-")
    if win == "full":
        return "precedence only"
    return "intervals only" if prec == "none" else "both"


def percent(short, long):
    a, b = float(short["points"]), float(long["points"])
    return 100 * (b - a) / a if a > 0 else 0.0


def cell(values, spread):
    mean = statistics.mean(values)
    if not spread:
        return f"{mean:+.2f}"
    return f"{mean:+.2f} ± {statistics.stdev(values) / len(values) ** 0.5:.2f}"


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    manifest, run_dir = read(sys.argv[1]), Path(sys.argv[2])
    runs = {name: (read(run_dir / f"{name}.tsv"), read(run_dir / f"{name}_long.tsv")) for name in SETS}
    change = {name: {f: percent(short[f], long[f]) for f in manifest} for name, (short, long) in runs.items()}
    kinds = sorted({row["variant"] for row in manifest.values()}, key=lambda v: (CLASSES.index(kind_class(v)), v))
    groups = [(kind, lambda row, kind=kind: row["variant"] == kind, False) for kind in kinds]
    groups += [("all", lambda row: True, True)]
    groups += [(f"N = {n}", lambda row, n=n: row["N"] == n, True) for n in ("300", "500")]
    groups += [(c, lambda row, c=c: kind_class(row["variant"]) == c, True) for c in CLASSES]
    print("| kind | " + " | ".join(SETS.values()) + " |")
    print("|:--|" + "--:|" * len(SETS))
    for label, member, spread in groups:
        files = [file for file, row in manifest.items() if member(row)]
        label = label if not spread else f"{label}, {len(files)} instances"
        print(f"| {label} | " + " | ".join(cell([change[name][f] for f in files], spread) for name in SETS) + " |")
    for name, (short, long) in runs.items():
        print(f"\n{name}")
        for time, run in (("4.3 s", short), ("30 s", long)):
            points = [float(row["points"]) for row in run.values()]
            invalid = sum(row["valid"] != "yes" for row in run.values())
            longest = max(float(row["seconds"]) for row in run.values())
            print(f"  {time}: mean points {statistics.mean(points):.4f}, invalid orders {invalid}, longest run {longest:.3f} s")
        same = [file for file in manifest if short[file]["points"] == long[file]["points"]]
        print(f"  same points at both times: {len(same)} {same}")
        for file in sorted(manifest, key=lambda f: -change[name][f])[:5]:
            print(f"  {change[name][file]:+.2f} % {file}")


main()
