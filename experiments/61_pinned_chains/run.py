import statistics
import sys
from pathlib import Path

sys.path.insert(0, "tools")
import evaluate
from gen_chains import generate

out = Path("scratch/61_pinned_chains")
evaluate.build_solvers(out, solver="59_cost_first")

for i, share in enumerate((0.10, 0.03, 0.20)):
    files = [generate(out, 61000 + 16*i + j, share) for j in range(16)]
    pairs = [(f, 1 << ((j+k) % 3)) for j, f in enumerate(files) for k in range(3)]
    jobs = [(out / "solver", ["4.3", str(w)], f, out / f"{f.stem}-{w}.out") for f, w in pairs]
    results = evaluate.run_all(jobs)
    assert all(r["clean"] and r["valid"] == "yes" for r in results)
    points = {p: float(r["points"]) for p, r in zip(pairs, results)}
    for w in [2, 4]:
        changes = [points[f, w] - points[f, 1] for f in files]
        print(share, w, sum(x > 0 for x in changes), statistics.mean(changes), statistics.stdev(changes)/4, flush=True)
