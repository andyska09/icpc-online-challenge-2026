"""The standard check of a solver file. It prints one line for each test and ends with PASS or FAIL.

uv run tools/check_solver.py FILE.cpp

The tests: the file builds without a warning, is below 64 KB, and has no comment and no `__builtin_`. On the 1000
small instances every order is valid and has the points of the exhaustive search. On the dev set every order is
valid. A build with the address and undefined-behaviour sanitizers reports nothing. tools/check_moves.cpp finds no
move whose change or validity differs from a full recomputation.
"""
import csv
import subprocess
import sys
from pathlib import Path

from check_comments import lines_of
from evaluate import BIN, RELEASE, ROOT, SANITIZED, build, lock, run_all

SMALL = ROOT / "instances/small"
DEV = ROOT / "instances/dev"
WORK = ROOT / "scratch/runs/check"
SIZE_LIMIT = 64 * 1024


def main():
    if sys.argv[1:2] in ([], ["--help"]):
        sys.exit(__doc__)
    source = Path(sys.argv[1])
    passed_all = True

    def line(text, passed):
        nonlocal passed_all
        passed_all &= passed
        print(f"{'ok  ' if passed else 'FAIL'} {text}", flush=True)

    def runs(binary, jobs):
        return run_all([(BIN / binary, [str(limit)], instance, WORK / (instance.stem + ".out")) for instance, limit in jobs])

    built, warnings = build(source, BIN / "check_release")
    line(f"builds with g++-14, warnings: {len(warnings)}", built and not warnings)
    line(f"size {source.stat().st_size} bytes, limit {SIZE_LIMIT}", source.stat().st_size < SIZE_LIMIT)
    comments = len(lines_of(source))
    line(f"comments: {comments}, CODING_STANDARDS.md allows none", not comments)
    line("standard library only: no __builtin_", "__builtin_" not in source.read_text())
    sanitized, _ = build(source, BIN / "check_san", SANITIZED)
    line("builds with the sanitizers", sanitized)
    flags = [*RELEASE, f'-DSOLVER="{source.resolve()}"']
    code = source.read_text()
    tests = [["walk", "5000", "3"], ["arcs"], ["chains", "3000"]]
    if "build_lists_pos(" in code:
        flags.append("-DPACKED_SOLVER")
    if "bool exchange_blocks(" in code:
        flags.append("-DCHECK_EXCHANGE")
        tests.append(["exchange"])
    with_moves, errors = build(ROOT / "tools/check_moves.cpp", BIN / "check_moves", flags)
    if not with_moves:
        print("\n".join(errors), file=sys.stderr)
    line("tools/check_moves.cpp builds with this solver", with_moves)
    small = sorted(SMALL.glob("*.in"))
    if not (built and sanitized and with_moves and small):
        sys.exit("FAIL" if small else "no small instances: run `bash tools/make_instances.sh small`")
    with open(DEV / "manifest.tsv") as f:
        dev = [DEV / row["file"] for row in csv.DictReader(f, delimiter="\t")]
    WORK.mkdir(parents=True, exist_ok=True)

    files = [ROOT / "samples/01.in", ROOT / "samples/02.in", *small[:60], *dev[::15]]
    with lock():
        modes = {}
        for mode in tests:
            run = subprocess.run([BIN / "check_moves", *mode, *files], capture_output=True, text=True)
            modes[mode[0]] = run.stdout.splitlines()[-1:] if run.returncode == 0 else ["FAIL"]
            if modes[mode[0]] != ["PASS"]:
                print(run.stdout, run.stderr, file=sys.stderr)
    line("moves against a full recomputation: " + ", ".join(f"{mode} {' '.join(last) or 'crash'}" for mode, last in modes.items()),
         all(last == ["PASS"] for last in modes.values()))

    results = runs("check_release", [(instance, 0.2) for instance in small])
    valid = sum(r["valid"] == "yes" for r in results)
    best = [float(i.with_suffix(".brute").read_text().split("best_points: ")[1].split()[0]) for i in small]
    equal = sum(abs(float(r["points"]) - b) <= 1e-9 * max(1, b) + 1e-10 for r, b in zip(results, best))
    line(f"small instances at 0.2 s: valid {valid} of {len(small)}, points of the exhaustive search {equal} of {len(small)}",
         valid == equal == len(small))

    results = runs("check_release", [(instance, 0.5) for instance in dev])
    valid = sum(r["valid"] == "yes" for r in results)
    line(f"dev instances at 0.5 s: valid {valid} of {len(dev)}", valid == len(dev))

    sample = [(instance, 0.2) for instance in small[::10]] + [(instance, 1.0) for instance in dev[::6]]
    results = runs("check_san", sample)
    clean = sum(r["clean"] and r["valid"] == "yes" for r in results)
    line(f"sanitizer build: clean and valid {clean} of {len(sample)} runs", clean == len(sample))

    print("PASS" if passed_all else "FAIL")
    return 0 if passed_all else 1


sys.exit(main())
