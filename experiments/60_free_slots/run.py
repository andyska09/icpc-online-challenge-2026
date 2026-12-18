import csv
import statistics
import sys
from pathlib import Path

sys.path.insert(0, "tools")
import evaluate

out = Path("scratch/60_free_slots")
base = out / "cooling"
solver = out / "free_slots"


def files(name):
    folder = Path("instances") / name
    with (folder / "manifest.tsv").open() as f:
        return [folder / row["file"] for row in csv.DictReader(f, delimiter="\t")
                if int(row["M"]) and row["variant"].split("-")[2] in ("pinned", "pin10")]


def measure(paths, binary, args=()):
    jobs = [(binary, ["4.3", *map(str, args)], path, out / f"{path.stem}.out") for path in paths]
    rows = evaluate.run_all(jobs)
    assert all(r["valid"] == "yes" and r["clean"] for r in rows)
    return [float(r["points"]) for r in rows]


def compare(paths, ref, args):
    changes = [a - b for a, b in zip(measure(paths, solver, args), ref)]
    print(paths[0].parent.name, *args, flush=True)
    for kind in ["pin10", "pinned", "all"]:
        sub = [v for v, path in zip(changes, paths) if kind == "all" or f"-{kind}-" in path.name]
        if sub:
            print(kind, len(sub), f"{statistics.mean(sub):+.4f} ± {statistics.stdev(sub) / len(sub)**0.5:.4f}",
                  sum(v > 0 for v in sub), flush=True)
    return statistics.mean(changes)


evaluate.build_solvers(out, free_slots="60_free_slots", cooling="54_cooling")

screen = files("mirror2")
reference = measure(screen, base)
winner = max([(0.35, 0.10), (0.5, 0.05), (0.65, 0.025)], key=lambda args: compare(screen, reference, args))
test = files("judge_like")
compare(test, measure(test, base), winner)
