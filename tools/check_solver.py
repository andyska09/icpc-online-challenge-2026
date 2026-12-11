"""The standard check of a solver file. It prints one line for each test and ends with PASS or FAIL.

uv run tools/check_solver.py FILE.cpp

The tests: the file builds without a warning, is below 64 KB, and has no comment and no `__builtin_`. On the 1000 small instances every order is
valid and has the points of the exhaustive search. On the dev set every order is valid. A build with the
address and undefined-behaviour sanitizers reports nothing.
"""
import csv
import fcntl
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from check_comments import lines_of

ROOT = Path(__file__).resolve().parent.parent
BIN = ROOT / "scratch/bin"
SMALL = ROOT / "scratch/instances/small"
DEV = ROOT / "scratch/instances/dev"
WORK = ROOT / "scratch/runs/check"
SIZE_LIMIT = 64 * 1024


def build(compiler, source, binary):
    done = subprocess.run([*compiler, "-o", binary, source], capture_output=True, text=True)
    warnings = [text for text in done.stderr.splitlines() if "overriding deployment version" not in text]
    return done.returncode == 0, warnings


def run(binary, instance, limit):
    output = WORK / (instance.stem + ".out")
    with open(instance) as stdin, open(output, "w") as stdout:
        done = subprocess.run([binary, str(limit)], stdin=stdin, stdout=stdout, stderr=subprocess.PIPE)
    report = subprocess.run([BIN / "local_scorer", instance, output], capture_output=True, text=True).stdout
    fields = dict(text.split(": ", 1) for text in report.splitlines() if ": " in text)
    fields["clean"] = done.returncode == 0 and not done.stderr
    return fields


def main():
    if sys.argv[1:2] in ([], ["--help"]):
        sys.exit(__doc__)
    source = Path(sys.argv[1])
    passed_all = True

    def line(text, passed):
        nonlocal passed_all
        passed_all &= passed
        print(f"{'ok  ' if passed else 'FAIL'} {text}", flush=True)

    built, warnings = build(["g++-14", "-std=c++20", "-O2", "-Wall", "-Wextra"], source, BIN / "check_release")
    line(f"builds with g++-14, warnings: {len(warnings)}", built and not warnings)
    line(f"size {source.stat().st_size} bytes, limit {SIZE_LIMIT}", source.stat().st_size < SIZE_LIMIT)
    comments = len(lines_of(source))
    line(f"comments: {comments}, CODING_STANDARDS.md allows none", not comments)
    line("standard library only: no __builtin_", "__builtin_" not in source.read_text())
    with_sanitizers = ["clang++", "-std=c++20", "-O1", "-g", "-fsanitize=address,undefined"]
    sanitized, _ = build(with_sanitizers, source, BIN / "check_san")
    line("builds with the sanitizers", sanitized)
    small = sorted(SMALL.glob("*.in"))
    if not (built and sanitized and small):
        sys.exit("FAIL" if small else "no small instances: run `bash tools/make_instances.sh small`")
    with open(DEV / "manifest.tsv") as f:
        dev = [DEV / row["file"] for row in csv.DictReader(f, delimiter="\t")]
    WORK.mkdir(parents=True, exist_ok=True)

    with open(ROOT / "scratch/runs/evaluate.lock", "w") as lock, ThreadPoolExecutor(8) as pool:
        fcntl.flock(lock, fcntl.LOCK_EX)
        results = list(pool.map(lambda instance: run(BIN / "check_release", instance, 0.2), small))
        valid = sum(r.get("valid") == "yes" for r in results)
        best = [float(i.with_suffix(".brute").read_text().split("best_points: ")[1].split()[0]) for i in small]
        equal = sum(abs(float(r.get("points", 0)) - b) <= 1e-9 * max(1, b) + 1e-10 for r, b in zip(results, best))
        line(f"small instances at 0.2 s: valid {valid} of {len(small)}, points of the exhaustive search {equal} of {len(small)}",
             valid == equal == len(small))

        results = list(pool.map(lambda instance: run(BIN / "check_release", instance, 0.5), dev))
        valid = sum(r.get("valid") == "yes" for r in results)
        line(f"dev instances at 0.5 s: valid {valid} of {len(dev)}", valid == len(dev))

        sample = [(instance, 0.2) for instance in small[::10]] + [(instance, 1.0) for instance in dev[::6]]
        results = list(pool.map(lambda job: run(BIN / "check_san", *job), sample))
        clean = sum(r["clean"] and r.get("valid") == "yes" for r in results)
        line(f"sanitizer build: clean and valid {clean} of {len(sample)} runs", clean == len(sample))

    print("PASS" if passed_all else "FAIL")
    return 0 if passed_all else 1


sys.exit(main())
