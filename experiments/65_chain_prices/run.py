import statistics
import sys
from pathlib import Path

sys.path.insert(0, "tools")
import evaluate
from gen_chains import generate

out = Path("scratch/65_chain_prices")
names = ["54_cooling", "63_selective"]
evaluate.build_solvers(out, **{name: name for name in names})
solvers = [out / name for name in names]

for prices in ["log", "linear"]:
    folder = out / prices
    folder.mkdir(exist_ok=True)
    files = [generate(folder, seed, 0.10, prices == "linear") for seed in range(65000, 65024)]
    scores = evaluate.paired_scores(files, solvers, folder)
    diff = [scores[f, solvers[1]] - scores[f, solvers[0]] for f in files]
    print(prices, len(diff), sum(x > 0 for x in diff), statistics.mean(diff),
          statistics.stdev(diff) / len(diff)**0.5, flush=True)
