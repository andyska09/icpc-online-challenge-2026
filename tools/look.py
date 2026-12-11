"""Quick look: run solver settings on a few instances, 8 at once, and print the points.

uv run tools/look.py BINARY "ARGS 1" "ARGS 2" ...
"""
import sys

from evaluate import ROOT, run_all

QUICK = ROOT / "scratch/instances/quick"
DEV = ROOT / "scratch/instances/dev"
INSTANCES = [QUICK / "gain_500.in", QUICK / "loose_500.in", QUICK / "mixed_500.in"] + sorted(
    p for p in DEV.glob("*n500*.in") if "none-full" in p.name or "pairs-full" in p.name or "chains-full" in p.name)


def main():
    if sys.argv[1:2] in ([], ["--help"]):
        sys.exit(__doc__)
    binary, settings = sys.argv[1], sys.argv[2:]
    out = ROOT / "scratch/runs/look"
    out.mkdir(parents=True, exist_ok=True)
    jobs = [(binary, args.split(), instance, out / f"{instance.stem}_{col}.out") for col, args in enumerate(settings) for instance in INSTANCES]
    points = [float(result["points"]) for result in run_all(jobs)]
    width = len(INSTANCES)
    print(f"{'instance':46s}" + "".join(f"{i:>10d}" for i in range(len(settings))))
    for row, instance in enumerate(INSTANCES):
        print(f"{instance.stem[:46]:46s}" + "".join(f"{points[col * width + row]:10.4f}" for col in range(len(settings))))
    print(f"{'mean':46s}" + "".join(f"{sum(points[col * width:(col + 1) * width]) / width:10.4f}" for col in range(len(settings))))
    for col, args in enumerate(settings):
        print(col, args)


main()
