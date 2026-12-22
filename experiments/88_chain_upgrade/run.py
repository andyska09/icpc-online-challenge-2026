import math
import statistics
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import evaluate
from mirror_bench import bench

WORK = ROOT / "scratch" / HERE.name
WORK.mkdir(parents=True, exist_ok=True)


def run_hard_t23(base, cand):
    folder = ROOT / "scratch/w3_ap_dual/hard_t23"
    files = sorted(folder.glob("*.in"))
    assert files, "hard_t23 empty"
    with evaluate.lock():
        evaluate.BIN.mkdir(exist_ok=True, parents=True)
        for label, src in [("local_scorer", ROOT / "local_scorer.cpp"), ("base", base), ("v88", cand)]:
            binary = (evaluate.BIN if label == "local_scorer" else WORK) / label
            ok, issues = evaluate.build(src, binary)
            if not ok or issues:
                raise RuntimeError("\n".join(issues))
        pairs = [(f, ["base", "v88"][(i + j) % 2]) for i, f in enumerate(files) for j in range(2)]
        jobs = [(WORK / k, ["4.3"], f, WORK / f"ht_{k}_{f.name}.out") for f, k in pairs]
        results = evaluate.run_all(jobs)
    scores = {}
    times = {}
    for (f, k), res in zip(pairs, results):
        if res["valid"] != "yes" or not res["clean"]:
            raise RuntimeError((f.name, k, res))
        scores[(k, f.name)] = float(res["points"])
        times[(k, f.name)] = res["seconds"]
    diffs = [scores[("v88", f.name)] - scores[("base", f.name)] for f in files]
    b_sum = sum(scores[("base", f.name)] for f in files)
    se = statistics.stdev(diffs) / math.sqrt(len(diffs)) if len(diffs) > 1 else 0.0
    print(f"hard_t23 v88 vs fresh v87: {sum(d > 0 for d in diffs)}/{len(diffs)}  "
          f"{statistics.mean(diffs):+.4f} ± {se:.4f} pts  total {100 * sum(diffs) / b_sum:+.4f}%  "
          f"max {max(times[('v88', f.name)] for f in files):.3f}s", flush=True)


def main():
    base = ROOT / "solver/main.cpp"
    cand = HERE / "main.cpp"
    mode = sys.argv[1] if len(sys.argv) > 1 else "all"
    if mode in ("all", "hard"):
        run_hard_t23(base, cand)
    if mode in ("all", "safety"):
        for ds in ("mirror2", "mirror"):
            bench(WORK, {"base": base, "v88": cand}, ds, tag="safety")


if __name__ == "__main__":
    main()
