import math
import statistics
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import evaluate
from mirror_bench import bench, patched, read

WORK = ROOT / "scratch" / HERE.name


def pairs(path):
    out = WORK / f"{path.stem}.out"
    with path.open() as f, out.open("w") as dest:
        run = subprocess.run([WORK / "pairs", "4.3"], stdin=f, stdout=dest,
                             stderr=subprocess.PIPE, text=True, check=True)
    subprocess.run([evaluate.BIN / "local_scorer", path, out], stdout=subprocess.DEVNULL, check=True)
    values = list(map(float, run.stderr.split()))
    assert len(values) == 6
    return values[:5]


def selected(r):
    return "nopin" in r["variant"] and int(r["seed"]) % 4 == 0


bench(WORK, {"stagger": HERE / "stagger.diff"}, select=selected)
bench(WORK, {"four": HERE / "four.diff"}, tag="four",
      select=lambda r: "nopin" in r["variant"] and int(r["seed"]) % 4 != 3)
with evaluate.lock():
    source = patched(WORK, HERE / "pairs.diff")
    ok, issues = evaluate.build(source, WORK / "pairs")
    if not ok or issues:
        raise RuntimeError("\n".join(issues))
    folder = ROOT / "instances/mirror3"
    files = [folder / r["file"] for r in read(folder / "manifest.tsv") if selected(r)]
    with ThreadPoolExecutor(8) as pool:
        for i, col in enumerate(zip(*pool.map(pairs, files))):
            print(i, sum(x > 0 for x in col), statistics.mean(col), statistics.stdev(col) / math.sqrt(len(col)))
