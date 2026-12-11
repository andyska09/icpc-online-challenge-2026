"""Quick look: run solver settings on a few instances, 8 at once, and print the points.

uv run tools/locked.py uv run tools/look.py BINARY "ARGS 1" "ARGS 2" ...
"""
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
QUICK = ROOT / "scratch/04_plain_search/inst"
DEV = ROOT / "scratch/instances/dev"
INSTANCES = [QUICK / "gain_500.in", QUICK / "loose_500.in", QUICK / "mixed_500.in"] + sorted(
    p for p in DEV.glob("*n500*.in") if "none-full" in p.name or "pairs-full" in p.name or "chains-full" in p.name)


def run(job):
    binary, args, instance = job
    out = ROOT / "scratch/runs/look" / f"{instance.stem}_{abs(hash(args))}.out"
    with open(instance) as stdin, open(out, "w") as stdout:
        subprocess.run([binary, *args.split()], stdin=stdin, stdout=stdout, stderr=subprocess.DEVNULL)
    report = subprocess.run([ROOT / "scratch/bin/local_scorer", instance, out], capture_output=True, text=True).stdout
    return float(report.split("points: ")[1].split()[0]) if "points: " in report else 0.0


def main():
    if sys.argv[1:2] in ([], ["--help"]):
        sys.exit(__doc__)
    binary, settings = sys.argv[1], sys.argv[2:]
    (ROOT / "scratch/runs/look").mkdir(exist_ok=True)
    jobs = [(binary, args, instance) for args in settings for instance in INSTANCES]
    with ThreadPoolExecutor(8) as pool:
        points = list(pool.map(run, jobs))
    width = len(INSTANCES)
    print(f"{'instance':46s}" + "".join(f"{i:>10d}" for i in range(len(settings))))
    for row, instance in enumerate(INSTANCES):
        print(f"{instance.stem[:46]:46s}" + "".join(f"{points[col * width + row]:10.4f}" for col in range(len(settings))))
    print(f"{'mean':46s}" + "".join(f"{sum(points[col * width:(col + 1) * width]) / width:10.4f}" for col in range(len(settings))))
    for col, args in enumerate(settings):
        print(col, args)


main()
