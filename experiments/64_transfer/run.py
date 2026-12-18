import csv
import statistics
import sys
from pathlib import Path

sys.path.insert(0, "tools")
import evaluate

out = Path("scratch/64_transfer")
names = ["50_drag_moves", "54_cooling", "63_selective"]
evaluate.build_solvers(out, **{name: name for name in names})
solvers = [out / name for name in names]

folder = Path("instances/judge_like")
with (folder / "manifest.tsv").open() as f:
    files = [folder / r["file"] for r in csv.DictReader(f, delimiter="\t") if r["N"] == "500"]
scores = evaluate.paired_scores(files, solvers, out)
for group in [files, [f for f in files if "-none-full-" not in f.name]]:
    for solver in solvers[:-1]:
        diff = [scores[f, solvers[-1]] - scores[f, solver] for f in group]
        print(solver.name, len(diff), sum(x > 0 for x in diff), statistics.mean(diff), statistics.stdev(diff) / len(diff)**0.5)
