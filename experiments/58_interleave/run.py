import csv
import statistics
import sys
from pathlib import Path

sys.path.insert(0, "tools")
import evaluate

out = Path("scratch/58_interleave")
with (Path("instances/mirror2") / "manifest.tsv").open() as f:
    files = [Path("instances/mirror2") / r["file"] for r in csv.DictReader(f, delimiter="\t")]

evaluate.build_solvers(out, solver="58_interleave")

jobs = [(out / "solver", ["4.3", str((i + t) % 3)], file, out / f"{i}_{(i + t) % 3}.out")
        for i, file in enumerate(files) for t in range(3)]
data = evaluate.run_all(jobs)
assert all(row["clean"] and row["valid"] == "yes" for row in data)
print("Longest run", max(row["seconds"] for row in data))
for name in ["all", "chains", "pin10"]:
    ids = [i for i, file in enumerate(files) if name == "all" or name in file.name]
    for mode in [1, 2]:
        changes = [float(data[3*i + (mode-i)%3]["points"]) - float(data[3*i + (-i)%3]["points"]) for i in ids]
        print(name, mode, len(ids), sum(x > 0 for x in changes), statistics.mean(changes),
              statistics.stdev(changes) / len(ids)**0.5)
