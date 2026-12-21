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
import time
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import evaluate

OUT = ROOT / "experiments/75_mirror_check"
WORK = ROOT / "scratch/75_mirror_check"
JUDGE_44 = ROOT / "experiments/18_judge_match/judge_44.txt"
JUDGE_63 = ROOT / "experiments/18_judge_match/judge_63.txt"
JUDGE_74 = ROOT / "experiments/18_judge_match/judge_74.txt"
MIRROR_SEED = 48000
MIRROR_SEEDS = [0, 1, 2]
MIRROR2_SEEDS = [0]
TIME_ARG = "4.3"
ROW_RE = re.compile(r"#(\d+): OK \[(\d+)ms, (\d+)MB\]: points ([\d.]+)")

SEED_HEADER = """uint64_t BASE_SEED = 0x9E3779B97F4A7C15ULL;
uint64_t init_base_seed() {
    const char* env = std::getenv("SOLVER_SEED");
    if (!env || !*env) return 0x9E3779B97F4A7C15ULL;
    uint64_t idx = std::strtoull(env, nullptr, 10);
    if (idx == 0) return 0x9E3779B97F4A7C15ULL;
    uint64_t z = 0x9E3779B97F4A7C15ULL + idx * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}
"""


def make_seeded(src_path, dst_path, old_rng_line, new_rng_line, main_anchor):
    text = src_path.read_text()
    assert old_rng_line in text, f"missing rng line in {src_path}"
    assert main_anchor in text, f"missing main anchor in {src_path}"
    text = text.replace(old_rng_line, new_rng_line, 1)
    idx = text.index("struct Rng")
    text = text[:idx] + SEED_HEADER + text[idx:]
    text = text.replace(main_anchor, main_anchor + "\nBASE_SEED = init_base_seed();", 1)
    dst_path.write_text(text)


def load_judge_file(path):
    return {int(m[1]): (int(m[2]), int(m[3]), float(m[4])) for m in ROW_RE.finditer(path.read_text())}


def instance_switches(path):
    tokens = path.read_text().split()
    it = iter(tokens)
    n = int(next(it))
    _l0 = int(next(it))
    budget = int(next(it))
    o = [0] * n
    pin = [0] * n
    pout = [0] * n
    for i in range(n):
        _q = next(it)
        o[i] = int(next(it))
        pin[i] = int(next(it))
        pout[i] = int(next(it))
    for _ in range(2 * n * n):
        next(it)
    m = int(next(it))
    succ = [[] for _ in range(n)]
    pred = [[] for _ in range(n)]
    for _ in range(m):
        u = int(next(it)) - 1
        v = int(next(it)) - 1
        succ[u].append(v)
        pred[v].append(u)
    glo = [0] * n
    ghi = [0] * n
    for i in range(n):
        glo[i] = int(next(it)) - 1
        ghi[i] = int(next(it)) - 1
    lo = glo[:]
    hi = ghi[:]
    deg = [len(pred[v]) for v in range(n)]
    tp = [v for v in range(n) if deg[v] == 0]
    k = 0
    while k < len(tp):
        u = tp[k]
        k += 1
        for v in succ[u]:
            deg[v] -= 1
            if deg[v] == 0:
                tp.append(v)
    for u in tp:
        for v in succ[u]:
            if lo[u] + 1 > lo[v]:
                lo[v] = lo[u] + 1
    for u in reversed(tp):
        for v in succ[u]:
            if hi[v] - 1 < hi[u]:
                hi[u] = hi[v] - 1
    drag_on = any(succ[a] for a in range(n))
    all_full = all(ghi[a] - glo[a] == n - 1 for a in range(n))
    only_prec = drag_on and all_full
    p_raw = sum(ghi[a] - glo[a] != n - 1 for a in range(n))
    only_pins = (not drag_on) and all(ghi[a] - glo[a] == n - 1 or hi[a] == lo[a] for a in range(n)) and p_raw > 0 and 4 * p_raw <= n
    ln = sum(o)
    l0 = _l0
    fx = 0
    ed = 0
    tw = 0
    pc_ok = True
    for a in range(n):
        if len(succ[a]) > 1 or len(pred[a]) > 1 or (ghi[a] - glo[a] != n - 1 and glo[a] != ghi[a]):
            pc_ok = False
        ed += len(succ[a])
        if ghi[a] - glo[a] != n - 1:
            fx += 1
        tw += pin[a] * (2 * l0 + ln - o[a]) + 2 * o[a] * pout[a]
    slow = drag_on or not all_full
    cf = slow and pc_ok and fx > 0 and 2 * ed >= n and 5 * tw >= 8 * budget
    pn = sum(lo[a] == hi[a] for a in range(n))
    return {
        "pn_pos": pn > 0,
        "cf": cf,
        "all_full": all_full,
        "only_pins": only_pins,
        "only_prec": only_prec,
    }


def run_job(job):
    solver_bin, solver_name, seed, set_name, inst_path, out_path = job
    env = os.environ.copy()
    env["SOLVER_SEED"] = str(seed)
    start = time.perf_counter()
    with open(inst_path) as stdin, open(out_path, "w") as stdout:
        done = subprocess.run([str(solver_bin), TIME_ARG], stdin=stdin, stdout=stdout, stderr=subprocess.PIPE, env=env)
    seconds = time.perf_counter() - start
    report = subprocess.run([str(evaluate.BIN / "local_scorer"), str(inst_path), str(out_path)], capture_output=True, text=True).stdout
    fields = dict(line.split(": ", 1) for line in report.splitlines() if ": " in line)
    ended = done.returncode == 0
    return {
        "set": set_name,
        "solver": solver_name,
        "seed": seed,
        "file": inst_path.name,
        "valid": fields.get("valid", "no") if ended else "no",
        "points": float(fields.get("points", "0")) if ended else 0.0,
        "seconds": seconds,
        "clean": ended and not done.stderr,
    }


def paired_pct(pairs):
    pcts = [100.0 * (v74 - v63) / v63 for v63, v74 in pairs if v63 > 0]
    n = len(pcts)
    mean = st.mean(pcts)
    se = st.stdev(pcts) / math.sqrt(n) if n > 1 else 0.0
    tot63 = sum(v63 for v63, _ in pairs)
    tot74 = sum(v74 for _, v74 in pairs)
    agg = 100.0 * (tot74 - tot63) / tot63 if tot63 > 0 else 0.0
    wins = sum(v74 > v63 for v63, v74 in pairs)
    losses = sum(v74 < v63 for v63, v74 in pairs)
    return agg, mean, se, tot74 - tot63, wins, losses, n


def main():
    WORK.mkdir(parents=True, exist_ok=True)
    OUT.mkdir(parents=True, exist_ok=True)
    v63_src = WORK / "v63.cpp"
    v74_src = WORK / "v74.cpp"
    v63_bin = WORK / "v63"
    v74_bin = WORK / "v74"
    make_seeded(
        ROOT / "experiments/63_selective/main.cpp",
        v63_src,
        "uint64_t s = 0x9E3779B97F4A7C15ULL;",
        "uint64_t s = BASE_SEED;",
        "int main(int argc, char** argv) {",
    )
    make_seeded(
        ROOT / "solver/main.cpp",
        v74_src,
        "u64 s=0x9E3779B97F4A7C15ULL;",
        "u64 s=BASE_SEED;",
        "int main(int argc,char** argv){",
    )
    with evaluate.lock():
        for src, dst in [(ROOT / "local_scorer.cpp", evaluate.BIN / "local_scorer"), (v63_src, v63_bin), (v74_src, v74_bin)]:
            ok, errs = evaluate.build(src, dst)
            if not ok or any("warning:" in line for line in errs):
                sys.exit("\n".join(errs))

    manifests = {}
    switches = {}
    for set_name in ["mirror", "mirror2"]:
        with (ROOT / "instances" / set_name / "manifest.tsv").open() as f:
            rows = list(csv.DictReader(f, delimiter="\t"))
        manifests[set_name] = rows
        for r in rows:
            p = ROOT / "instances" / set_name / r["file"]
            switches[(set_name, r["file"])] = instance_switches(p)

    out_dir = WORK / "outs"
    out_dir.mkdir(parents=True, exist_ok=True)
    jobs = []
    for set_name, seeds in [("mirror", MIRROR_SEEDS), ("mirror2", MIRROR2_SEEDS)]:
        for i, row in enumerate(manifests[set_name]):
            inst_path = ROOT / "instances" / set_name / row["file"]
            for seed in seeds:
                pair = [("v63", v63_bin), ("v74", v74_bin)]
                if (i + seed) % 2:
                    pair.reverse()
                for name, binary in pair:
                    out_path = out_dir / f"{set_name}_{name}_s{seed}_{inst_path.stem}.out"
                    jobs.append((binary, name, seed, set_name, inst_path, out_path))

    print(f"Running {len(jobs)} jobs under evaluate lock...", flush=True)
    with evaluate.lock():
        for binary in [v63_bin, v74_bin]:
            with open(ROOT / "samples/01.in") as sample:
                subprocess.run([str(binary), "0.05"], stdin=sample, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        with ThreadPoolExecutor(8) as pool:
            results = list(pool.map(run_job, jobs))

    assert all(r["clean"] and r["valid"] == "yes" for r in results), "invalid or failed run detected"
    tsv_path = OUT / "results.tsv"
    with tsv_path.open("w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=["set", "solver", "seed", "file", "valid", "points", "seconds"], delimiter="\t")
        w.writeheader()
        for r in results:
            w.writerow({k: (f"{r[k]:.10f}" if k == "points" else f"{r[k]:.3f}" if k == "seconds" else r[k]) for k in w.fieldnames})

    j44 = load_judge_file(JUDGE_44)
    j63 = load_judge_file(JUDGE_63)
    j74 = load_judge_file(JUDGE_74)
    small_tests = {t for t, (_, mem, _) in j44.items() if mem == 0}
    large_tests = {t for t, (_, mem, _) in j44.items() if mem > 0}

    by = defaultdict(list)
    for r in results:
        by[(r["set"], r["file"], r["solver"])].append(r["points"])

    max_sec = max(r["seconds"] for r in results)
    mean_sec = st.mean(r["seconds"] for r in results)
    print(f"All {len(results)} outputs valid. Mean time {mean_sec:.3f} s, max time {max_sec:.3f} s")

    j_all = [(j63[t][2], j74[t][2]) for t in range(1, 26)]
    j_sm = [(j63[t][2], j74[t][2]) for t in sorted(small_tests)]
    j_lg = [(j63[t][2], j74[t][2]) for t in sorted(large_tests)]
    print("\nJudge v74 vs v63:")
    for label, ps in [("all (25)", j_all), ("small 0MB (13)", j_sm), ("large 3MB (12)", j_lg)]:
        agg, mean, se, dsum, w, l, n = paired_pct(ps)
        print(f"  {label:16s}: sum_d={dsum:+.3f} agg={agg:+.3f}% mean={mean:+.3f}%±{se:.3f}% W/L={w}/{l}")

    for set_name in ["mirror", "mirror2"]:
        rows = manifests[set_name]
        all_p = []
        sm_p = []
        lg_p = []
        by_sw = defaultdict(list)
        by_var = defaultdict(list)
        best_vs_mean_74 = []
        best_vs_mean_63 = []
        sm_bvm_74 = []
        lg_bvm_74 = []
        for row in rows:
            fn = row["file"]
            p63s = by[(set_name, fn, "v63")]
            p74s = by[(set_name, fn, "v74")]
            m63 = st.mean(p63s)
            m74 = st.mean(p74s)
            all_p.append((m63, m74))
            by_var[row["variant"]].append((m63, m74))
            sw = switches[(set_name, fn)]
            for k in ["pn_pos", "cf", "all_full", "only_pins", "only_prec"]:
                by_sw[f"{k}={int(sw[k])}"].append((m63, m74))
            if set_name == "mirror":
                seed_num = int(row["seed"])
                test_num = (seed_num - MIRROR_SEED) // 4 + 1
                if test_num in small_tests:
                    sm_p.append((m63, m74))
                    sm_bvm_74.append(100.0 * (max(p74s) - m74) / m74)
                else:
                    lg_p.append((m63, m74))
                    lg_bvm_74.append(100.0 * (max(p74s) - m74) / m74)
                best_vs_mean_74.append(100.0 * (max(p74s) - m74) / m74)
                best_vs_mean_63.append(100.0 * (max(p63s) - m63) / m63)
            elif set_name == "mirror2":
                if int(row["N"]) <= 160:
                    sm_p.append((m63, m74))
                else:
                    lg_p.append((m63, m74))

        print(f"\n=== {set_name} ===")
        for label, ps in [("all", all_p), ("small", sm_p), ("large", lg_p)]:
            agg, mean, se, dsum, w, l, n = paired_pct(ps)
            s25 = dsum * 25.0 / n
            print(f"  {label:16s} (n={n:3d}): 25-sum_d={s25:+.3f} agg={agg:+.3f}% mean={mean:+.3f}%±{se:.3f}% W/L={w}/{l}")
        tot63_25 = sum(a for a, _ in all_p) * 25.0 / len(all_p)
        tot74_25 = sum(b for _, b in all_p) * 25.0 / len(all_p)
        print(f"  25-test totals: v63={tot63_25:.3f}, v74={tot74_25:.3f}")
        if set_name == "mirror":
            print(f"  best-of-3 vs mean-of-3 (v74): all={st.mean(best_vs_mean_74):+.3f}% small={st.mean(sm_bvm_74):+.3f}% large={st.mean(lg_bvm_74):+.3f}%")
            print(f"  best-of-3 vs mean-of-3 (v63): all={st.mean(best_vs_mean_63):+.3f}%")
        print("  By switch:")
        for k in sorted(by_sw):
            agg, mean, se, dsum, w, l, n = paired_pct(by_sw[k])
            print(f"    {k:12s} (n={n:3d}): agg={agg:+.3f}% mean={mean:+.3f}%±{se:.3f}% W/L={w}/{l}")
        print("  By variant:")
        for k in sorted(by_var):
            agg, mean, se, dsum, w, l, n = paired_pct(by_var[k])
            print(f"    {k:30s} (n={n:2d}): agg={agg:+.3f}% mean={mean:+.3f}%±{se:.3f}% W/L={w}/{l}")


if __name__ == "__main__":
    main()
