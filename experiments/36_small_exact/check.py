"""Compare the exact program with tools/brute.cpp, which tries all orders.

uv run experiments/36_small_exact/check.py OUT_DIR NAME ...

For each NAME it reads OUT_DIR/exact/NAME.txt and NAME.score, OUT_DIR/brute/NAME.txt (brute on the instance)
and OUT_DIR/brute/NAME.free.txt (brute on the instance with the budget 10^15, so the budget never binds).
It prints the largest difference of each value, and its exit code is 1 if one is above 1e-9.
"""
import math
import sys
from pathlib import Path

TOLERANCE = 1e-9


def fields(path):
    return dict(line.split(": ", 1) for line in Path(path).read_text().splitlines() if ": " in line)


def differences(out, name):
    exact = fields(out / "exact" / f"{name}.txt")
    scored = fields(out / "exact" / f"{name}.score")
    brute = fields(out / "brute" / f"{name}.txt")
    free = fields(out / "brute" / f"{name}.free.txt")
    best = float(brute["best_points"])
    log_u = math.log(float(exact["q"]) + 100 * (int(exact["n"]) - 1))
    return {
        "points": abs(float(exact["points"]) - best) / best,
        "scorer points": abs(float(scored["points"]) - best) / best,
        "bound below best": max(0.0, best - float(exact["bound"])) / best,
        "least cost": abs(int(exact["least_cost"]) - int(brute["cost_min"])),
        "best gain and risk": abs(float(exact["nb_max"]) - log_u - float(free["nb_valid"])),
    }


def main():
    if len(sys.argv) < 2 or sys.argv[1] == "--help":
        sys.exit(__doc__)
    out = Path(sys.argv[1])
    found = [differences(out, name) for name in sys.argv[2:]]
    worst = {key: max(d[key] for d in found) for key in found[0]}
    print(f"check against brute on {len(found)} instances, largest difference:")
    for key, value in worst.items():
        print(f"  {key}\t{value:.3g}")
    return 1 if any(value > TOLERANCE for value in worst.values()) else 0


if __name__ == "__main__":
    sys.exit(main())
