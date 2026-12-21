import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from mirror_bench import bench, summary

WORK = ROOT / "scratch" / HERE.name
solvers = {p.stem: p for p in sorted(HERE.glob("*.diff"))}
first = bench(WORK, solvers, select=lambda r: int(r["seed"]) % 4 == 0)
fresh = bench(WORK, {"p5_cuts": solvers["p5_cuts"]}, select=lambda r: int(r["seed"]) % 4 != 0, tag="fresh")
print("p5_cuts on all cases")
summary(first["p5_cuts"] + fresh["p5_cuts"])
