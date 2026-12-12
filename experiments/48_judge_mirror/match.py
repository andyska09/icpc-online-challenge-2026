"""Match each judge test to the kind and size of ours with the nearest fingerprint, and check the mirror set.

uv run experiments/48_judge_mirror/match.py RUNS_DIR [HYPOTHESIS]

RUNS_DIR holds SOLVER_SET.tsv of tools/evaluate.py for the solvers old, s10, s30, s44 and s44b (s44 again).
The set mirror is left out of the match. Its runs, and s44long_mirror.tsv at 30 s, give the mirror columns.
HYPOTHESIS names the sizes that each memory group of the judge allows: any, small or large.
"""
import csv
import math
import re
import statistics as st
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
JUDGE = ROOT / "experiments/18_judge_match"
ROW = re.compile(r"#(\d+): OK \[(\d+)ms, (\d+)MB\]: points ([\d.]+)")
CHANGES = ["old", "s10", "s30"]
FEATURES = ["lnp", "lnsd", *CHANGES]
SD_FLOOR = 0.005
BIAS_ONE_PAIR = 0.346
LN_SD_NOISE_JUDGE = 0.41
LN_SD_NOISE_PAIR = 1.23
SHRINK = 1
CLOSE = 5
SELECT_COUNT = 4
MIRROR_SEED = 48000
HYPOTHESES = {
    "any": {0: (1, 500), 3: (1, 500)},
    "small": {0: (1, 160), 3: (290, 480)},
    "large": {0: (1, 330), 3: (450, 500)},
}


def judge():
    runs = {k: {int(m[1]): (int(m[3]), float(m[4])) for m in ROW.finditer((JUDGE / f"judge_{k}.txt").read_text())}
            for k in ["old", "best", "30", "44", "44_again", "45"]}
    tests = {}
    for t in range(1, 26):
        group = [runs[k][t][1] for k in ["44", "44_again", "45"]]
        level = st.mean(group)
        sd = max(100 * st.stdev(group) / level, SD_FLOOR)
        raw = {k: runs[j][t][1] for k, j in zip(CHANGES, ["old", "best", "30"])}
        tests[t] = {"mem": runs["44"][t][0], "points": level, "lnp": math.log(level), "lnsd": math.log(sd), "sd": sd,
                    "raw": {**raw, "s44": level}, **{k: 100 * (raw[k] - level) / level for k in CHANGES}}
    return tests


def instances(runs_dir, mirror):
    points, meta = defaultdict(dict), {}
    for path in runs_dir.glob("*_*.tsv"):
        solver, _, group = path.stem.partition("_")
        if (group == "mirror") != mirror:
            continue
        with open(path) as f:
            for row in csv.DictReader(f, delimiter="\t"):
                family, variant, _, seed = row["file"].removesuffix(".in").split("_")
                points[(group, row["file"])][solver] = float(row["points"])
                meta[(group, row["file"])] = (family, variant, int(row["n"]), int(seed[1:]))
    out = []
    for key, p in points.items():
        if not all(s in p for s in ["s44", "s44b", *CHANGES]) or min(p.values()) <= 0:
            continue
        level = (p["s44"] + p["s44b"]) / 2
        sd = max(100 * abs(p["s44"] - p["s44b"]) / math.sqrt(2) / level, SD_FLOOR)
        out.append({"cell": meta[key][:3], "seed": meta[key][3], "raw": p, "points": level, "lnp": math.log(level),
                    "lnsd": math.log(sd) + BIAS_ONE_PAIR, "sd": sd, "noise": p["s44"] - p["s44b"],
                    "long": 100 * (p["s44long"] - level) / level if "s44long" in p else None,
                    **{k: 100 * (p[k] - level) / level for k in CHANGES}})
    return out


def cells(rows):
    by = defaultdict(list)
    for row in rows:
        by[row["cell"]].append(row)
    pooled = {}
    for f in FEATURES:
        groups = [[x[f] for x in xs] for xs in by.values() if len(xs) > 1]
        pooled[f] = sum((len(g) - 1) * st.variance(g) for g in groups) / sum(len(g) - 1 for g in groups)
    out = {}
    for cell, xs in by.items():
        k = len(xs)
        row = {"count": k, "points": st.mean(x["points"] for x in xs)}
        run_noise = 1.5 * st.mean(x["sd"] ** 2 for x in xs)
        for f in FEATURES:
            values = [x[f] for x in xs]
            prior = pooled[f] if f in ("lnp", "lnsd") else run_noise
            row[f] = st.mean(values)
            row[f + "_var"] = ((k - 1) * (st.variance(values) if k > 1 else 0) + SHRINK * prior) / (k - 1 + SHRINK)
        out[cell] = row
    return out


def distance(test, cell):
    k = cell["count"]
    d = (test["lnp"] - cell["lnp"]) ** 2 / (cell["lnp_var"] * (1 + 1 / k))
    spread = max(cell["lnsd_var"] - LN_SD_NOISE_PAIR, 0) + cell["lnsd_var"] / k + LN_SD_NOISE_JUDGE
    d += (test["lnsd"] - cell["lnsd"]) ** 2 / spread
    noise = test["sd"] ** 2 * (1 + 1 / 3)
    return d + sum((test[f] - cell[f]) ** 2 / (cell[f + "_var"] * (1 + 1 / k) + noise) for f in CHANGES)


def ranked(test, table, hypothesis, least=2):
    lo, hi = HYPOTHESES[hypothesis][test["mem"]]
    return sorted((distance(test, row), cell) for cell, row in table.items() if lo <= cell[2] <= hi and row["count"] >= least)


def name(cell):
    family, variant, n = cell
    return f"{'' if family == 'plain' else family + ' '}{variant}, {n}"


def mirror_rows(runs_dir):
    by = defaultdict(list)
    for row in instances(runs_dir, True):
        by[(row["seed"] - MIRROR_SEED) // 4 + 1].append(row)
    return by


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    runs_dir = Path(sys.argv[1])
    chosen = sys.argv[2] if len(sys.argv) > 2 else "small"
    tests, table = judge(), cells(instances(runs_dir, False))
    for hypothesis, sizes in HYPOTHESES.items():
        sums = {mem: sum(ranked(test, table, hypothesis)[0][0] for test in tests.values() if test["mem"] == mem)
                for mem in sizes}
        print(f"hypothesis {hypothesis}: sum of the best d2 " + ", ".join(
            f"{sums[mem]:.1f} on the {mem} MB tests (N {lo} to {hi})" for mem, (lo, hi) in sizes.items()))
    mirror = mirror_rows(runs_dir)
    print("\n| test | memory | judge points | judge old / 10 / 30 to 44 in % | best match | d2 | close cells "
          "| second kind | d2 | mirror points | mirror old / 10 / 30 to 44 in % | 30 s over 4.3 s in % |")
    print("|--:|--:|--:|:--|:--|--:|--:|:--|--:|--:|:--|--:|")
    totals = defaultdict(float)
    for t, test in tests.items():
        order = ranked(test, table, chosen, SELECT_COUNT)
        best = order[0]
        second = next(r for r in order if r[1][:2] != best[1][:2])
        m = mirror.get(t, [])
        cols = ["", "", ""]
        if m:
            cols = [f"{st.mean(x['points'] for x in m):.2f}",
                    " / ".join(f"{st.mean(x[k] for x in m):+.2f}" for k in CHANGES),
                    f"{st.mean(x['long'] for x in m):+.2f}" if all(x["long"] is not None for x in m) else ""]
            for k in [*CHANGES, "s44"]:
                totals[("judge", k)] += test["raw"][k]
                totals[("mirror", k)] += st.mean((x["raw"]["s44"] + x["raw"]["s44b"]) / 2 if k == "s44" else x["raw"][k]
                                                 for x in m)
        print(f"| {t} | {test['mem']} MB | {test['points']:.2f} | {' / '.join(f'{test[k]:+.2f}' for k in CHANGES)} "
              f"| {name(best[1])} | {best[0]:.1f} | {sum(d <= CLOSE for d, _ in order)} | {name(second[1])} "
              f"| {second[0]:.1f} | " + " | ".join(cols) + " |")
    if not mirror:
        return
    print("\n25-test total of each solver (mirror: mean of the 4 instances of each test):")
    for k in [*CHANGES, "s44"]:
        print(f"  {k}: judge {totals[('judge', k)]:.3f}, mirror {totals[('mirror', k)]:.3f}")
    rows = [x for xs in mirror.values() for x in xs]
    for a, b in [("s44", "s44b"), ("old", "s44"), ("s10", "s44"), ("s30", "s44")]:
        diffs = [x["raw"][b] - x["raw"][a] for x in rows]
        print(f"{b} against {a} on the mirror: {st.mean(diffs):+.4f} ± {st.stdev(diffs) / math.sqrt(len(diffs)):.4f} "
              f"points for each instance, {len(diffs)} instances")
    if all(x["long"] is not None for x in rows):
        gains = [x["raw"]["s44long"] - x["points"] for x in rows]
        print(f"30 s against 4.3 s on the mirror: {st.mean(gains):+.4f} ± {st.stdev(gains) / math.sqrt(len(gains)):.4f} "
              f"points for each instance, {100 * sum(gains) / sum(x['points'] for x in rows):+.2f} %")


main()
