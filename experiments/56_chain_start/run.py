import csv
import math
import statistics
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import evaluate

out = Path("scratch/56_chain_start")
solver = out / "solver"
evaluate.build_solvers(out, solver="56_chain_start")

files = []
for name in ("mirror2", "judge_like", "dev", "holdout"):
    folder = Path("instances") / name
    with open(folder / "manifest.tsv") as f:
        files.extend(folder / r["file"] for r in csv.DictReader(f, delimiter="\t")
                     if "-chains-" in r["variant"] and int(r["N"]) >= 150)

jobs = [(solver, ["4.3", "300", "12", "1", mode], file, out / f"{file.stem}.{mode}.out")
        for file in files for mode in ("1", "2", "3")]
rows = []
for first in range(0, len(jobs), 72):
    rows.extend(evaluate.run_all(jobs[first:first + 72]))
    print(len(rows), "of", len(jobs), flush=True)
assert all(r["valid"] == "yes" and r["clean"] for r in rows)
print("Longest run", max(r["seconds"] for r in rows))
points = [float(r["points"]) for r in rows]
for group in ("pin10", "pinned", "full", "all"):
    base = [i * 3 for i, file in enumerate(files) if group == "all" or f"-{group}-" in file.name]
    print(group, len(base), f"{statistics.mean(points[i] for i in base):.4f}")
    for variant in (1, 2):
        diff = [points[i + variant] - points[i] for i in base]
        print(f"{statistics.mean(diff):+.4f} ± {statistics.stdev(diff) / math.sqrt(len(diff)):.4f}",
              sum(d > 0 for d in diff), "wins")
