import csv
import math
import statistics
import sys
from pathlib import Path

from evaluate import run_all

out, base = map(Path, sys.argv[1:3])
with base.open() as f:
    rows = list(csv.DictReader(f, delimiter="\t"))
for mode in sys.argv[4:]:
    jobs = []
    for row in rows:
        instance = Path("instances/mirror2") / row["file"]
        start = base.with_suffix("") / (instance.stem + ".out")
        jobs.append((out / "main", [start, mode, sys.argv[3]], instance, out / (instance.stem + ".out")))
    results = run_all(jobs)
    assert all(r["clean"] and r["valid"] == "yes" for r in results)
    diff = [float(r["points"]) - float(b["points"]) for r, b in zip(results, rows)]
    assert min(diff) >= -1e-9
    for part in ["all", "chains", "pin10"]:
        vals = [d for d, row in zip(diff, rows) if part == "all" or part in row["file"]]
        print(mode, part, len(vals), sum(d > 1e-9 for d in vals), statistics.mean(vals),
              statistics.stdev(vals) / math.sqrt(len(vals)), max(vals), flush=True)
