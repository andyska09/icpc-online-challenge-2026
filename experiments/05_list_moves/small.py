import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path


def fields(text):
    return dict(line.split(": ", 1) for line in text.splitlines() if ": " in line)


def run(solver, args, scorer, instance, brute_dir, out_dir):
    output = out_dir / (instance.stem + ".out")
    with open(instance) as stdin, open(output, "w") as stdout:
        subprocess.run([solver, *args], stdin=stdin, stdout=stdout, check=True)
    report = fields(subprocess.run([scorer, instance, output], capture_output=True, text=True).stdout)
    best = float(fields((brute_dir / (instance.stem + ".brute")).read_text())["best_points"])
    points = float(report["points"]) if report.get("valid") == "yes" else -1.0
    return instance.stem, int(instance.read_text().split()[0]), points, best


def main():
    solver, scorer, instance_dir, brute_dir, out_dir, *args = sys.argv[1:]
    out_dir = Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    instances = sorted(Path(instance_dir).glob("*.in"))
    with ThreadPoolExecutor(2) as pool:
        rows = list(pool.map(lambda i: run(solver, args, scorer, i, Path(brute_dir), out_dir), instances))
    misses = [row for row in rows if abs(row[2] - row[3]) > 1e-9 * row[3] + 5e-11]
    for name, n, points, best in misses:
        print(f"miss\t{name}\tn={n}\tours {points:.10f}\tbest {best:.10f}\tratio {points / best if best else 0:.6f}")
    print(f"instances {len(rows)}, misses {len(misses)}, solver arguments {' '.join(args)}")
    print("PASS" if not misses else "FAIL")


main()
