import csv
import math
import statistics
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import evaluate
from mirror_bench import bench, read

WORK = ROOT / "scratch" / HERE.name
WORK.mkdir(parents=True, exist_ok=True)


def first_seed_set():
    seen = set()
    keep = set()
    for r in read(ROOT / "instances/mirror3/manifest.tsv"):
        key = (r["family"], r["test"])
        if key not in seen:
            seen.add(key)
            keep.add(r["file"])
    return keep


def stat_line(label, diffs, base_vals, times):
    n = len(diffs)
    pct = [100.0 * d / b for d, b in zip(diffs, base_vals)]
    md = statistics.mean(diffs)
    sd = statistics.stdev(diffs) / math.sqrt(n) if n > 1 else 0.0
    mp = statistics.mean(pct)
    sp = statistics.stdev(pct) / math.sqrt(n) if n > 1 else 0.0
    t = mp / sp if sp > 0 else 0.0
    tot = 100.0 * sum(diffs) / sum(base_vals)
    wins = sum(d > 0 for d in diffs)
    losses = sum(d < 0 for d in diffs)
    ties = n - wins - losses
    print(f"{label:16s} {wins:2d}/{losses:2d}/{ties:2d}  "
          f"{md:+.4f} ± {sd:.4f} pts  {mp:+.4f} ± {sp:.4f} %  "
          f"t={t:+.2f}  tot {tot:+.4f}%  max {max(times):.3f}s", flush=True)


def compare_pair(rows_a, rows_b, name_a, name_b, show_fam=False):
    ma = {r["file"]: r for r in rows_a}
    mb = {r["file"]: r for r in rows_b}
    files = sorted(set(ma) & set(mb))
    diffs = [ma[f]["points"] - mb[f]["points"] for f in files]
    bvals = [mb[f]["points"] for f in files]
    times = [ma[f]["seconds"] for f in files]
    stat_line(f"{name_a} vs {name_b}", diffs, bvals, times)
    if show_fam:
        fams = sorted({ma[f]["family"] for f in files})
        for fam in fams:
            ff = [f for f in files if ma[f]["family"] == fam]
            fd = [ma[f]["points"] - mb[f]["points"] for f in ff]
            fb = [mb[f]["points"] for f in ff]
            ft = [ma[f]["seconds"] for f in ff]
            stat_line(f"  {fam}", fd, fb, ft)


def load_tsv(path):
    rows = read(path)
    out = {}
    for r in rows:
        out.setdefault(r["solver"], []).append(dict(
            solver=r["solver"],
            file=r["file"],
            family=r["family"],
            points=float(r["points"]),
            seconds=float(r["seconds"]),
        ))
    return out


def report():
    sa = load_tsv(WORK / "mirror3_stage_a.tsv") if (WORK / "mirror3_stage_a.tsv").exists() else {}
    sb = load_tsv(WORK / "mirror3_stage_b.tsv") if (WORK / "mirror3_stage_b.tsv").exists() else {}
    if sa:
        print("=== STAGE A (FIRST 25) ===", flush=True)
        for k in sa:
            if k != "base":
                compare_pair(sa[k], sa["base"], k, "base")
        for a, b in [("f2fav_ap", "f2fav"), ("f2fav_s2_l25_ap", "f2fav_s2_l25")]:
            if a in sa and b in sa:
                compare_pair(sa[a], sa[b], a, b)
    if sb:
        print("=== STAGE B (FRESH 75) ===", flush=True)
        for k in sb:
            if k != "base":
                compare_pair(sb[k], sb["base"], k, "base", show_fam=True)
        for a, b in [("f2fav_ap", "f2fav"), ("f2fav_s2_l25_ap", "f2fav_s2_l25")]:
            if a in sb and b in sb:
                compare_pair(sb[a], sb[b], a, b, show_fam=True)
    if sa and sb:
        print("=== COMBINED (100) ===", flush=True)
        comb = {k: sa[k] + sb[k] for k in sb if k in sa}
        for k in comb:
            if k != "base":
                compare_pair(comb[k], comb["base"], k, "base", show_fam=True)
        for a, b in [("f2fav_ap", "f2fav"), ("f2fav_s2_l25_ap", "f2fav_s2_l25")]:
            if a in comb and b in comb:
                compare_pair(comb[a], comb[b], a, b, show_fam=True)


def run_hard_t23(base, cand, label):
    folder = ROOT / "scratch/w3_ap_dual/hard_t23"
    files = sorted(folder.glob("*.in"))
    assert files, "hard_t23 empty"
    with evaluate.lock():
        evaluate.BIN.mkdir(exist_ok=True, parents=True)
        for nm, src in [("local_scorer", ROOT / "local_scorer.cpp"), ("base", base), (label, cand)]:
            binary = (evaluate.BIN if nm == "local_scorer" else WORK) / nm
            ok, issues = evaluate.build(src, binary)
            if not ok or issues:
                raise RuntimeError("\n".join(issues))
        pairs = [(f, ["base", label][(i + j) % 2]) for i, f in enumerate(files) for j in range(2)]
        jobs = [(WORK / k, ["4.3"], f, WORK / f"ht_{k}_{f.name}.out") for f, k in pairs]
        results = evaluate.run_all(jobs)
    scores = {}
    times = {}
    for (f, k), res in zip(pairs, results):
        if res["valid"] != "yes" or not res["clean"]:
            raise RuntimeError((f.name, k, res))
        scores[(k, f.name)] = float(res["points"])
        times[(k, f.name)] = res["seconds"]
    diffs = [scores[(label, f.name)] - scores[("base", f.name)] for f in files]
    bvals = [scores[("base", f.name)] for f in files]
    ts = [times[(label, f.name)] for f in files]
    stat_line(f"ht23 {label}", diffs, bvals, ts)


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else "stage_a"
    all_srcs = {
        "base": ROOT / "solver/main.cpp",
        "f2fav": WORK / "f2fav.cpp",
        "f2fav_s2_l25": WORK / "f2fav_s2_l25.cpp",
        "f2fav_ap": WORK / "f2fav_ap.cpp",
        "f2fav_s2_l25_ap": WORK / "f2fav_s2_l25_ap.cpp",
    }
    if mode == "stage_a":
        keep = first_seed_set()
        assert len(keep) == 25, len(keep)
        bench(WORK, all_srcs, "mirror3", select=lambda r: r["file"] in keep, tag="stage_a")
        report()
    elif mode == "stage_b":
        keys = sys.argv[2:] if len(sys.argv) > 2 else list(all_srcs.keys())
        if "base" not in keys:
            keys = ["base", *keys]
        keep = first_seed_set()
        srcs = {k: all_srcs[k] for k in keys}
        bench(WORK, srcs, "mirror3", select=lambda r: r["file"] not in keep, tag="stage_b")
        report()
    elif mode == "report":
        report()
    elif mode == "hard":
        cand = HERE / "main.cpp"
        run_hard_t23(ROOT / "solver/main.cpp", cand, "v89")
    elif mode == "safety":
        cand = HERE / "main.cpp"
        for ds in ("mirror2", "mirror"):
            bench(WORK, {"base": ROOT / "solver/main.cpp", "v89": cand}, ds, tag="safety")
    else:
        raise ValueError(mode)


if __name__ == "__main__":
    main()
