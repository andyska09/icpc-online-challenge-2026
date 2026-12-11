import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
SMALL = ROOT / "scratch/instances/small"
OUT = ROOT / "scratch/07_beam/small"


def fields(text):
    return dict(line.split(": ", 1) for line in text.splitlines() if ": " in line)


def run(command, instance):
    output = OUT / (instance.stem + ".out")
    with open(instance) as stdin, open(output, "w") as stdout:
        subprocess.run(command, stdin=stdin, stdout=stdout, check=True)
    report = fields(subprocess.run([ROOT / "scratch/bin/local_scorer", instance, output], capture_output=True, text=True).stdout)
    best = float(fields(instance.with_suffix(".brute").read_text())["best_points"])
    points = float(report["points"]) if report.get("valid") == "yes" else -1.0
    return instance.stem, points, best


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    command = sys.argv[1:]
    with ThreadPoolExecutor(8) as pool:
        rows = list(pool.map(lambda instance: run(command, instance), sorted(SMALL.glob("*.in"))))
    misses = [row for row in rows if abs(row[1] - row[2]) > 1e-9 * row[2] + 5e-11]
    for name, points, best in misses:
        print(f"miss\t{name}\tours {points:.10f}\tbest {best:.10f}\tratio {points / best if best else 0:.6f}")
    print(f"instances {len(rows)}, misses {len(misses)}, command {' '.join(command[1:])}")


main()
