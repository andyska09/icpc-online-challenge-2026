import csv
import subprocess
import sys
from pathlib import Path

from fixed import fixed
from verify import verify

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import evaluate
from gen_mirror3 import SPECS, make_one
from mirror_bench import patched, read, summary

WORK = ROOT / "scratch" / HERE.name


def build(src, binary, extra=()):
    ok, issues = evaluate.build(src, binary, [*evaluate.RELEASE, *extra])
    if not ok or issues:
        raise RuntimeError("\n".join(issues))


def timed(base, candidate):
    cases = []
    for spec in SPECS:
        if spec[1] != "F1":
            continue
        for k in range(24):
            seed = 82000 + 24 * spec[0] + k
            path = WORK / f"F1_t{spec[0]}_s{seed}.in"
            make_one(spec, seed, path)
            cases.append(path)
    cases += sorted((ROOT / "instances/mirror3").glob("F1_*.in"))
    solvers = (WORK / "v74", WORK / "weak")
    build(base, solvers[0])
    build(candidate, solvers[1])
    pairs = [(p, solvers[(i+j) % 2]) for i,p in enumerate(cases) for j in range(2)]
    jobs = [(s, [], p, WORK / f"{s.name}_{p.stem}.out") for p,s in pairs]
    results = evaluate.run_all(jobs)
    scores = {}
    for pair, r in zip(pairs, results):
        if r["valid"] != "yes" or not r["clean"]:
            raise RuntimeError((pair, r))
        scores[pair] = r
    rows = []
    for path in cases:
        a, b = [scores[path, s] for s in solvers]
        rows.append(dict(file=path.name, family=path.name.split("_")[1], base=float(a["points"]),
                         points=float(b["points"]), seconds=b["seconds"], base_time=a["seconds"]))
    with (WORK / "paired.tsv").open("w") as f:
        writer = csv.DictWriter(f, fieldnames=rows[0], delimiter="\t", lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    print("Fresh")
    summary(rows[:48])
    print("Original")
    summary(rows[48:])


def main():
    WORK.mkdir(parents=True, exist_ok=True)
    evaluate.BIN.mkdir(parents=True, exist_ok=True)
    base = WORK / "v74.cpp"
    base.write_bytes(subprocess.check_output(["git", "show", "2270616:solver/main.cpp"]))
    candidate = patched(WORK, HERE / "weak.diff")
    with evaluate.lock():
        build(ROOT / "local_scorer.cpp", evaluate.BIN / "local_scorer")
        timed(base, candidate)
    fixed()
    verify()
    subprocess.run([sys.executable, ROOT / "tools/check_solver.py", candidate], check=True)


if __name__ == "__main__":
    main()
