import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from mirror_bench import bench

WORK = ROOT / "scratch" / HERE.name
WORK.mkdir(parents=True, exist_ok=True)
base = WORK / "base.cpp"
base.write_bytes(subprocess.check_output(["git", "show", "2270616:solver/main.cpp"]))
for dataset in ("mirror3", "mirror2", "mirror"):
    bench(WORK, {"base": base, "combined": HERE / "main.cpp"}, dataset)
