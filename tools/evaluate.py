"""Run a solver on one instance set, score each order with the organizers' scorer, write a TSV.

uv run tools/evaluate.py SOLVER_BINARY SET_DIR RESULT_TSV [--jobs 8] [--min-n 0] [-- solver args]

Only one timed pass runs at a time, so that timed runs keep 8 quiet cores.
macOS checks a new binary at its first start for about 0.3 s, so one short run comes before the timed runs.
The other tools build, run and score through this file: build, score, run_all and lock.
"""
import argparse
import csv
import fcntl
import os
import subprocess
import sys
import time
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from contextlib import contextmanager
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BIN = ROOT / "scratch/bin"
RELEASE = ["g++-14", "-std=c++20", "-O2", "-Wall", "-Wextra"]
SANITIZED = ["clang++", "-std=c++20", "-O1", "-g", "-fsanitize=address,undefined"]
HELD = "EVALUATE_LOCK_HELD"


@contextmanager
def lock():
    if os.environ.get(HELD):
        yield
        return
    path = ROOT / "scratch/runs/evaluate.lock"
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w") as f:
        fcntl.flock(f, fcntl.LOCK_EX)
        os.environ[HELD] = "1"
        try:
            yield
        finally:
            del os.environ[HELD]


def build(source, binary, compiler=RELEASE):
    done = subprocess.run([*compiler, "-o", binary, source], capture_output=True, text=True)
    warnings = [text for text in done.stderr.splitlines() if "overriding deployment version" not in text]
    return done.returncode == 0, warnings


def build_solvers(out, **solvers):
    out.mkdir(parents=True, exist_ok=True)
    BIN.mkdir(parents=True, exist_ok=True)
    with lock():
        sources = {out / name: Path("experiments") / folder / "main.cpp" for name, folder in solvers.items()}
        sources[BIN / "local_scorer"] = Path("local_scorer.cpp")
        for binary, source in sources.items():
            ok, errors = build(source, binary)
            if not ok or any("warning:" in line for line in errors):
                sys.exit("\n".join(errors))


def score(solver, solver_args, instance, output):
    start = time.perf_counter()
    with open(instance) as stdin, open(output, "w") as stdout:
        done = subprocess.run([solver, *solver_args], stdin=stdin, stdout=stdout, stderr=subprocess.PIPE)
    seconds = time.perf_counter() - start
    report = subprocess.run([BIN / "local_scorer", instance, output], capture_output=True, text=True).stdout
    fields = dict(line.split(": ", 1) for line in report.splitlines() if ": " in line)
    ended = done.returncode == 0
    return {
        **fields,
        "valid": fields.get("valid", "no") if ended else "no",
        "points": fields.get("points", "0") if ended else "0",
        "seconds": seconds,
        "clean": ended and not done.stderr,
    }


def run_all(jobs, workers=8):
    with lock():
        for solver in dict.fromkeys(job[0] for job in jobs):
            with open(ROOT / "samples/01.in") as sample:
                subprocess.run([solver, "0.05"], stdin=sample, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        with ThreadPoolExecutor(workers) as pool:
            return list(pool.map(lambda job: score(*job), jobs))


def paired_scores(files, solvers, out):
    count = len(solvers)
    pairs = [(file, solvers[(i + j) % count]) for i, file in enumerate(files) for j in range(count)]
    jobs = [(solver, [], file, out / f"{file.stem}-{solver.name}.out") for file, solver in pairs]
    rows = run_all(jobs)
    assert all(r["clean"] and r["valid"] == "yes" for r in rows)
    print("Longest run", max(r["seconds"] for r in rows))
    return {pair: float(r["points"]) for pair, r in zip(pairs, rows)}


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
    jobs = [
        (args.solver, args.solver_args, args.set_dir / row["file"], out_dir / (Path(row["file"]).stem + ".out"))
        for row in manifest
    ]
    rows = []
    for row, result in zip(manifest, run_all(jobs, args.jobs)):
        cost, _, budget = result.get("cost", "0 / 1").partition(" / ")
        rows.append({
            "file": row["file"],
            "family": row["family"],
            "n": row["N"],
            "valid": result["valid"],
            "points": result["points"],
            "cost_over_budget": f"{int(cost) / int(budget):.6f}",
            "gain": result.get("gain", "0"),
            "risk": result.get("risk", "0"),
            "seconds": f"{result['seconds']:.3f}",
        })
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


if __name__ == "__main__":
    sys.exit(main())
