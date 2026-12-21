# /// script
# requires-python = ">=3.11"
# ///
import csv
import math
import os
import re
import statistics as st
import subprocess
import sys
import tempfile
import time
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import evaluate

SET_DIR = ROOT / "instances/mirror3"
OUT_DIR = ROOT / "experiments/77_mirror3"
ROW_RE = re.compile(r"#(\d+): OK \[(\d+)ms, (\d+)MB\]: points ([\d.]+)")
M_NAMES = ["none", "<=0.5N", "<=N", "<=3N", "<=8N", ">8N"]
W_NAMES = ["all_full", "pins_only", "narrow<=20", "wide_nopin", "med_nopin", "mixed_pin"]
A_NAMES = ["sym_S", "sparse_S", "block_S", "corr_SR", "skew_R", "unif_SR"]
C_NAMES = ["chains", "shallow<=4", "layers", "deep>N/4", "sparse_tree", "sparse_dag", "dense_dag"]
D_NAMES = ["0pin>0.65", "0pin>0.35", "0pin<=0.35", "pin<=5%", "pin5-15%", "pin>15%"]
X_NAMES = ["<0.20", "<0.35", "<0.50", "<0.65", "<0.78", "<0.88", "<0.95", "<0.995", ">=0.995"]
Y_NAMES = ["S<10", "S<25", "S<42", "Smid_Q<25", "Smid_Q>=25", "S>58"]


def parse_judge(path):
    return {int(m[1]): (int(m[2]), int(m[3]), float(m[4])) for m in ROW_RE.finditer(path.read_text())}


def run_timed(args):
    label, bin_path, limit, inst_path, out_path = args
    t0 = time.perf_counter()
    with open(inst_path) as fin, open(out_path, "w") as fout:
        proc = subprocess.run([str(bin_path), limit], stdin=fin, stdout=fout, stderr=subprocess.PIPE)
    sec = time.perf_counter() - t0
    sc = subprocess.run([str(evaluate.BIN / "local_scorer"), str(inst_path), str(out_path)], capture_output=True, text=True).stdout
    fields = dict(l.split(": ", 1) for l in sc.splitlines() if ": " in l)
    return {
        "label": label,
        "file": inst_path.name,
        "valid": fields.get("valid", "no") if proc.returncode == 0 else "no",
        "points": float(fields.get("points", "0")) if proc.returncode == 0 else 0.0,
        "seconds": sec,
        "clean": proc.returncode == 0 and not proc.stderr,
    }


def run_probe_one(args):
    t, p, bin_path = args
    with tempfile.NamedTemporaryFile(delete=False) as tf:
        out = tf.name
    with open(p) as fin, open(out, "w") as fout:
        proc = subprocess.run(["/usr/bin/time", "-l", str(bin_path)], stdin=fin, stdout=fout, stderr=subprocess.PIPE, text=True)
    rss = int(re.search(r"(\d+)\s+maximum resident set size", proc.stderr).group(1)) / (1024 * 1024)
    u = float(re.search(r"([\d.]+)\s+user", proc.stderr).group(1))
    s = float(re.search(r"([\d.]+)\s+sys", proc.stderr).group(1))
    sc = subprocess.run([str(evaluate.BIN / "local_scorer"), str(p), out], capture_output=True, text=True).stdout
    pts = float(dict(l.split(": ", 1) for l in sc.splitlines() if ": " in l)["points"])
    os.unlink(out)
    return t, (u + s) * 1000.0, rss, pts, ("valid: yes" in sc)


def write_tsv(path, rows):
    with path.open("w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=["file", "test", "family", "valid", "points", "seconds"], delimiter="\t")
        w.writeheader()
        for r in rows:
            w.writerow({
                "file": r["file"],
                "test": r["test"],
                "family": r["family"],
                "valid": r["valid"],
                "points": f"{r['points']:.10f}",
                "seconds": f"{r['seconds']:.3f}",
            })


def main():
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    manifest = list(csv.DictReader((SET_DIR / "manifest.tsv").open(), delimiter="\t"))
    by_file = {r["file"]: r for r in manifest}
    seed0 = [r for r in manifest if int(r["seed"]) == 77000 + (int(r["test"]) - 1) * 4]
    assert len(manifest) == 100 and len(seed0) == 25

    v63_bin = evaluate.BIN / "v63_m3"
    v74_bin = evaluate.BIN / "v74_m3"
    out_tmp = ROOT / "scratch/77_mirror3"
    out_tmp.mkdir(parents=True, exist_ok=True)

    with evaluate.lock():
        for src, dst in [
            (ROOT / "local_scorer.cpp", evaluate.BIN / "local_scorer"),
            (ROOT / "experiments/63_selective/main.cpp", v63_bin),
            (ROOT / "solver/main.cpp", v74_bin),
            (ROOT / "experiments/76_probes/probe1.cpp", evaluate.BIN / "probe1"),
            (ROOT / "experiments/76_probes/probe2.cpp", evaluate.BIN / "probe2"),
            (ROOT / "experiments/76_probes/probe3.cpp", evaluate.BIN / "probe3"),
        ]:
            ok, errs = evaluate.build(src, dst)
            assert ok, errs

        for b in [v63_bin, v74_bin]:
            with open(ROOT / "samples/01.in") as sample:
                subprocess.run([str(b), "0.05"], stdin=sample, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

        with ThreadPoolExecutor(8) as pool:
            r1 = dict((t, x) for t, *x in pool.map(run_probe_one, [(int(r["test"]), SET_DIR / r["file"], evaluate.BIN / "probe1") for r in seed0]))
            r2 = dict((t, x) for t, *x in pool.map(run_probe_one, [(int(r["test"]), SET_DIR / r["file"], evaluate.BIN / "probe2") for r in seed0]))
            r3 = dict((t, x) for t, *x in pool.map(run_probe_one, [(int(r["test"]), SET_DIR / r["file"], evaluate.BIN / "probe3") for r in seed0]))

            jobs = []
            for i, r in enumerate(manifest):
                p = SET_DIR / r["file"]
                pair = [("v63", v63_bin), ("v74", v74_bin)]
                if i % 2:
                    pair.reverse()
                for lbl, b in pair:
                    jobs.append((lbl, b, "4.3", p, out_tmp / f"{lbl}_{p.stem}.out"))
            for r in seed0:
                p = SET_DIR / r["file"]
                jobs.append(("v74_30", v74_bin, "30", p, out_tmp / f"v74_30_{p.stem}.out"))
            timed = list(pool.map(run_timed, jobs))

    assert all(r["clean"] and r["valid"] == "yes" for r in timed), "invalid output detected"
    for lbl in ["v63", "v74", "v74_30"]:
        rows = []
        for r in timed:
            if r["label"] == lbl:
                m = by_file[r["file"]]
                rows.append({**r, "test": int(m["test"]), "family": m["family"]})
        rows.sort(key=lambda x: x["file"])
        fname = "v63_4.3.tsv" if lbl == "v63" else ("v74_4.3.tsv" if lbl == "v74" else "v74_30.tsv")
        write_tsv(OUT_DIR / fname, rows)

    j1 = parse_judge(ROOT / "experiments/76_probes/probe1_judge.txt")
    j2 = parse_judge(ROOT / "experiments/76_probes/probe2_judge.txt")
    j3 = parse_judge(ROOT / "experiments/76_probes/probe3_judge.txt")
    j63 = parse_judge(ROOT / "experiments/18_judge_match/judge_63.txt")
    j74 = parse_judge(ROOT / "experiments/18_judge_match/judge_74.txt")

    p63 = {r["file"]: r["points"] for r in timed if r["label"] == "v63"}
    p74 = {r["file"]: r["points"] for r in timed if r["label"] == "v74"}
    p30 = {r["file"]: r["points"] for r in timed if r["label"] == "v74_30"}

    exact = {"M": 0, "W": 0, "A": 0, "C": 0, "D": 0, "X": 0, "Y": 0}
    sums = defaultdict(float)
    for r in seed0:
        t = int(r["test"])
        c1j = round((j1[t][1] - 7.5) / 6.0)
        off1j = j1[t][1] - (10 + 6 * c1j)
        c1m = round((r1[t][1] - 12.5) / 6.0)
        mbj, wbj = divmod(c1j, 6)
        mbm, wbm = divmod(c1m, 6)
        aj = round((j2[t][0] - 215.0) / 64.0) // 10
        am = round((r2[t][0] - 200.0) / 64.0) // 10
        cj, dj = divmod(round((j2[t][1] - (12.0 + off1j)) / 5.0), 6)
        cm, dm = divmod(round((r2[t][1] - 14.0) / 5.0), 6)
        xj, yj = divmod(max(0, min(53, round((j3[t][0] - 915.0) / 60.0))), 6)
        xm, ym = divmod(max(0, min(53, round((r3[t][0] - 900.0) / 60.0))), 6)
        ubj = 25.0 + 1.5 * max(0, min(50, round((j3[t][1] - (12.0 + off1j)) / 4.0)))
        ubm = 25.0 + 1.5 * max(0, min(50, round((r3[t][1] - 14.0) / 4.0)))
        for k, a, b in [("M", mbm, mbj), ("W", wbm, wbj), ("A", am, aj), ("C", cm, cj), ("D", dm, dj), ("X", xm, xj), ("Y", ym, yj)]:
            if a == b:
                exact[k] += 1
        sums["smith_m"] += r2[t][2]
        sums["smith_j"] += j2[t][2]
        sums["greedy_m"] += r1[t][2]
        sums["greedy_j"] += j1[t][2]
        sums["sa025_m"] += r3[t][2]
        sums["sa025_j"] += j3[t][2]
        sums["v63_m"] += p63[r["file"]]
        sums["v63_j"] += j63[t][2]
        sums["v74_m"] += p74[r["file"]]
        sums["v74_j"] += j74[t][2]
        sums["v30_m"] += p30[r["file"]]
        sums["ub_m"] += ubm
        sums["ub_j"] += ubj

    print("Exact bucket matches (/25):", exact)
    for k in ["smith", "greedy", "sa025", "v63", "v74", "ub"]:
        mm, jj = sums[f"{k}_m"], sums[f"{k}_j"]
        print(f"  {k:6s}: mirror3={mm:7.2f} judge={jj:7.2f} ({100.0 * (mm - jj) / jj:+.2f}%)")

    by_fam_74_63 = defaultdict(list)
    by_fam_30_74 = defaultdict(list)
    for r in manifest:
        fn = r["file"]
        fam = r["family"]
        d = 100.0 * (p74[fn] - p63[fn]) / p63[fn]
        by_fam_74_63[fam].append(d)
        by_fam_74_63["ALL"].append(d)
    for r in seed0:
        fn = r["file"]
        fam = r["family"]
        d = 100.0 * (p30[fn] - p74[fn]) / p74[fn]
        by_fam_30_74[fam].append(d)
        by_fam_30_74["ALL"].append(d)

    print("\nFamily breakdown (v74 vs v63 at 4.3 s on 100, and v74 30 s vs 4.3 s on 25):")
    for fam in ["F1", "F2", "F3", "F4", "F5", "F6", "ALL"]:
        a = by_fam_74_63[fam]
        b = by_fam_30_74[fam]
        sea = st.stdev(a) / math.sqrt(len(a)) if len(a) > 1 else 0.0
        seb = st.stdev(b) / math.sqrt(len(b)) if len(b) > 1 else 0.0
        print(f"  {fam:3s}: v74_vs_v63={st.mean(a):+.3f}%±{sea:.3f}% (n={len(a):3d}) | 30s_vs_4.3s={st.mean(b):+.3f}%±{seb:.3f}% (n={len(b):2d})")
    print(f"All {len(timed)} outputs valid. Max 4.3s time: {max(r['seconds'] for r in timed if r['label'] != 'v74_30'):.3f} s")


if __name__ == "__main__":
    main()
