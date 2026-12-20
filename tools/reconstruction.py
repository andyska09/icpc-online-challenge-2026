import csv
import subprocess
from pathlib import Path

import evaluate


def cases():
    files = []
    for name in ["judge_like", "mirror2"]:
        folder = Path("instances") / name
        with (folder / "manifest.tsv").open() as f:
            for row in csv.DictReader(f, delimiter="\t"):
                kind = row["variant"]
                if name == "mirror2":
                    take = kind == "uniform-chains-pin10-edge"
                else:
                    take = row["N"] == "500" and ("-none-full-" not in kind or kind == "sparse-none-full-edge")
                if take:
                    files.append(folder / row["file"])
    assert len(files) == 48
    return files


def baseline(files, out):
    evaluate.build_solvers(out, v63="63_selective")
    for stage, seconds in [("base", "4.3"), ("long", "30")]:
        jobs = [(out / "v63", [seconds], f, out / f"{f.stem}.{stage}") for f in files]
        rows = evaluate.run_all(jobs)
        assert all(r["clean"] and r["valid"] == "yes" for r in rows)
        print(stage, len(rows), sum(float(r["points"]) for r in rows), max(r["seconds"] for r in rows), flush=True)


def score(file, order, allow_budget=False):
    proc = subprocess.run([evaluate.BIN / "local_scorer", file, order], capture_output=True, text=True)
    if proc.returncode:
        assert allow_budget and "token-cost budget exceeded" in proc.stdout, (order, proc.stdout)
    return float(proc.stdout.split("points: ")[1])
