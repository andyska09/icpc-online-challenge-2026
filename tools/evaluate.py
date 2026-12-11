"""Run a solver on one instance set, score each order with the organizers' scorer, write a TSV.

uv run tools/evaluate.py SOLVER_BINARY SET_DIR RESULT_TSV [--jobs 8] [--min-n 0] [-- solver args]

A lock file lets only one pass run at a time, so that timed runs keep 8 quiet cores.
macOS checks a new binary at its first start for about 0.3 s, so one short run comes before the timed runs.
"""
import argparse
import csv
import fcntl
import subprocess
import sys
import time
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SCORER = ROOT / "scratch/bin/local_scorer"


def run_one(solver, solver_args, row, set_dir, out_dir):
    instance = set_dir / row["file"]
    output = out_dir / (Path(row["file"]).stem + ".out")
    start = time.perf_counter()
    with open(instance) as stdin, open(output, "w") as stdout:
        code = subprocess.run([solver, *solver_args], stdin=stdin, stdout=stdout, stderr=subprocess.DEVNULL).returncode
    seconds = time.perf_counter() - start
    report = subprocess.run([SCORER, instance, output], capture_output=True, text=True).stdout
    fields = dict(line.split(": ", 1) for line in report.splitlines() if ": " in line)
    cost, _, budget = fields.get("cost", "0 / 1").partition(" / ")
    return {
        "file": row["file"],
        "family": row["family"],
        "n": row["N"],
        "valid": fields.get("valid", "no") if code == 0 else "no",
        "points": fields.get("points", "0") if code == 0 else "0",
        "cost_over_budget": f"{int(cost) / int(budget):.6f}",
        "gain": fields.get("gain", "0"),
        "risk": fields.get("risk", "0"),
        "seconds": f"{seconds:.3f}",
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("solver")
    parser.add_argument("set_dir", type=Path)
    parser.add_argument("result", type=Path)
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--min-n", type=int, default=0)
    parser.add_argument("solver_args", nargs="*")
    args = parser.parse_args()

    with open(args.set_dir / "manifest.tsv") as f:
        manifest = [row for row in csv.DictReader(f, delimiter="\t") if int(row["N"]) >= args.min_n]
    out_dir = args.result.with_suffix("")
    out_dir.mkdir(parents=True, exist_ok=True)
    with open(ROOT / "scratch/runs/evaluate.lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        with open(ROOT / "samples/01.in") as sample:
            subprocess.run([args.solver, "0.05"], stdin=sample, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        with ThreadPoolExecutor(args.jobs) as pool:
            rows = list(pool.map(lambda row: run_one(args.solver, args.solver_args, row, args.set_dir, out_dir), manifest))
    with open(args.result, "w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0]), delimiter="\t")
        writer.writeheader()
        writer.writerows(rows)

    by_family = defaultdict(list)
    for row in rows:
        by_family[row["family"]].append(float(row["points"]))
        by_family["all"].append(float(row["points"]))
    for family, points in by_family.items():
        print(f"{family}\t{len(points)}\t{sum(points) / len(points):.4f}")
    print(f"zero-point runs\t{sum(float(row['points']) == 0 for row in rows)}")
    print(f"longest run\t{max(float(row['seconds']) for row in rows):.3f} s")
    return 0


sys.exit(main())
