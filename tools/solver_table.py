"""Measure the solvers of solver/ on the holdout set and print the table for solver/README.md.

uv run tools/solver_table.py [NAME ...]   (default: main second third)

It also prints the leaders' mean points for each test from the public standings, if the API answers.
"""
import csv
import json
import subprocess
import sys
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FAMILIES = ["gain", "cost", "risk", "mixed"]
STANDINGS = "https://codeforces.com/api/contest.standings?contestId=2291"
PRELIMINARY_TESTS = 25


def measure(name):
    source = ROOT / "solver" / f"{name}.cpp"
    binary = ROOT / "scratch/bin" / f"holdout_{name}"
    result = ROOT / "scratch/runs/holdout" / f"{name}.tsv"
    result.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["g++-14", "-std=c++20", "-O2", "-Wall", "-Wextra", "-o", binary, source], check=True, stderr=subprocess.DEVNULL)
    subprocess.run(["uv", "run", ROOT / "tools/evaluate.py", binary, ROOT / "scratch/instances/holdout", result],
                   check=True, stdout=subprocess.DEVNULL)
    with open(result) as f:
        rows = list(csv.DictReader(f, delimiter="\t"))

    def mean(family):
        points = [float(row["points"]) for row in rows if family in (row["family"], "all")]
        return f"{sum(points) / len(points):.3f}"

    zeros = sum(float(row["points"]) == 0 for row in rows)
    longest = max(float(row["seconds"]) for row in rows)
    cells = [f"`{name}.cpp`", *(mean(family) for family in FAMILIES), mean("all"), str(zeros), f"{longest:.2f} s",
             f"{source.stat().st_size / 1024:.1f} KB"]
    return "| " + " | ".join(cells) + " |"


def leaders():
    try:
        with urllib.request.urlopen(urllib.request.Request(STANDINGS, headers={"User-Agent": "curl"}), timeout=60) as reply:
            rows = json.load(reply)["result"]["rows"]
    except Exception:
        return None
    places = ", ".join(f"place {place}: {rows[place - 1]['points'] / PRELIMINARY_TESTS:.2f}" for place in (1, 2, 3, 10))
    return f"Leaders on the judge, mean points for each of the {PRELIMINARY_TESTS} preliminary tests: {places}."


def main():
    if sys.argv[1:2] == ["--help"]:
        sys.exit(__doc__)
    names = sys.argv[1:] or ["main", "second", "third"]
    print("| solver | " + " | ".join(FAMILIES) + " | all | runs with 0 points | longest run | file size |")
    print("|:--|" + "--:|" * (len(FAMILIES) + 4))
    for name in names:
        print(measure(name), flush=True)
    line = leaders()
    if line:
        print("\n" + line)


main()
