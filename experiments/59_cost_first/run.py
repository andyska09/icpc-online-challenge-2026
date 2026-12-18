import csv
import math
import statistics
import sys
from pathlib import Path

sys.path.insert(0, "tools")
import evaluate

out = Path("scratch/59_cost_first")
evaluate.build_solvers(out, solver="59_cost_first")

with open("instances/mirror2/manifest.tsv") as f:
    files = [Path("instances/mirror2") / r["file"] for r in csv.DictReader(f, delimiter="\t")]
files.sort(key=lambda f: "uniform-chains-" not in f.name)
scores = {}
weights = [1, 2, 0.5]
for start in range(0, len(files), 20):
    pairs = [(f, weights[(i + j) % 3]) for i, f in enumerate(files[start:start + 20]) for j in range(3)]
    jobs = [(out / "solver", ["4.3", str(w)], f, out / f"{f.stem}-{w}.out") for f, w in pairs]
    for key, row in zip(pairs, evaluate.run_all(jobs)):
        assert row["clean"] and row["valid"] == "yes"
        cost, budget = map(int, row["cost"].split(" / "))
        scores[key] = float(row["points"]), cost / budget
    print(start + 20, flush=True)
    if start in (0, 80):
        for w in weights[1:]:
            changes, costs, arcs = [], [], []
            for f in files[:start + 20]:
                a, ca = scores[f, 1]
                b, cb = scores[f, w]
                changes.append(b - a)
                costs.append(ca - cb)
                arcs.append(math.log(b / a) - (ca - cb))
            print(w, sum(x > 0 for x in changes), statistics.mean(changes), statistics.stdev(changes) / len(changes)**0.5,
                  statistics.mean(costs), statistics.mean(arcs), flush=True)
