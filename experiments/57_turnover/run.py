import csv
import statistics
import sys
from pathlib import Path

sys.path.insert(0, "tools")
import evaluate

out = Path("scratch/57_turnover")
instances = Path("instances/mirror2")
screen, test = [], []
with (instances / "manifest.tsv").open() as f:
    for row in csv.DictReader(f, delimiter="\t"):
        (screen if int(row["seed"]) % 3 == 0 else test).append(row["file"])


def measure(solver, files, args):
    scores = {}
    for i in range(0, len(files), 40):
        batch = files[i:i + 40]
        jobs = [(solver, args, instances / file, out / file.replace(".in", ".out")) for file in batch]
        for file, result in zip(batch, evaluate.run_all(jobs)):
            if result["valid"] != "yes" or not result["clean"]:
                sys.exit((file, result))
            scores[file] = float(result["points"])
    return scores


def compare(files, power):
    scores = measure(out / "turnover", files, ["4.3", str(power)])
    changes = [scores[file] - reference[file] for file in files]
    mean = statistics.mean(changes)
    error = statistics.stdev(changes) / len(files) ** 0.5
    print(len(files), power, f"{mean:+.4f} ± {error:.4f}", sum(x > 0 for x in changes), flush=True)
    return mean


evaluate.build_solvers(out, turnover="57_turnover", cooling="54_cooling")
reference = measure(out / "cooling", screen + test, ["4.3"])
winner = max([0.5, 1.5, 3.0], key=lambda power: compare(screen, power))
compare(test, winner)
