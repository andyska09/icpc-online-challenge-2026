import csv
import math
import random
import statistics
import subprocess
import sys
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, "tools")
import evaluate
from reconstruction import baseline, cases, score

out = Path("scratch/69_cyclic_gaps")
arms = [
    ("cap8_int", 8, 8, 0),
    ("cap8_2gap", 8, 8, 2),
    ("cap8_3gap", 8, 8, 3),
    ("cap12_3gap", 12, 12, 3),
    ("all_2gap", 999, 10, 2),
    ("all_3gap", 999, 10, 3),
]
diag_configs = [(8, 8), (12, 12), (999, 10)]


def path(file, stage):
    return out / f"{file.stem}.{stage}"


def family_of(file):
    return file.stem.rsplit("_n", 1)[0].removeprefix("plain_")


def pinned_cases():
    files = []
    for f in cases():
        fam = family_of(f)
        if fam in ("uniform-chains-pin10-edge", "block-chains-pinned-mid",
                   "uniform-layers-pinned-edge", "uniform-local-pinned-tight"):
            files.append(f)
    for folder, need_n in [("instances/mirror2", "400"), ("instances/plain", "500")]:
        p = Path(folder)
        with (p / "manifest.tsv").open() as fh:
            for row in csv.DictReader(fh, delimiter="\t"):
                if row["variant"] == "block-chains-pinned-mid" and row["N"] == need_n:
                    files.append(p / row["file"])
    assert len(files) == 27, len(files)
    return files


def build(name, flags):
    ok, errors = evaluate.build(Path(__file__).with_name("main.cpp"), out / name, flags)
    if not ok or any("warning:" in line for line in errors):
        sys.exit("\n".join(errors))


def make_pinned_small(src, best_ord, dst_in, dst_ord, rng):
    toks = src.read_text().split()
    n = int(toks[0])
    l0 = toks[1]
    budget = toks[2]
    idx = 3
    agents = []
    for _ in range(n):
        agents.append(" ".join(toks[idx:idx + 4]))
        idx += 4
    s_rows = [" ".join(toks[idx + r * n:idx + (r + 1) * n]) for r in range(n)]
    idx += n * n
    r_rows = [" ".join(toks[idx + r * n:idx + (r + 1) * n]) for r in range(n)]
    idx += n * n
    m = int(toks[idx])
    idx += 1
    edges = [f"{toks[idx + 2 * e]} {toks[idx + 2 * e + 1]}" for e in range(m)]
    num_pins = min(max(2, n // 3), max(2, n - 3))
    pin_pos = sorted(rng.sample(range(n), num_pins))
    lo = [1] * n
    hi = [n] * n
    for p in pin_pos:
        a = best_ord[p] - 1
        lo[a] = hi[a] = p + 1
    lines = [f"{n} {l0} {budget}", *agents, *s_rows, *r_rows, str(m), *edges]
    lines += [f"{lo[i]} {hi[i]}" for i in range(n)]
    dst_in.write_text("\n".join(lines) + "\n")
    dst_ord.write_text(" ".join(str(x) for x in best_ord) + "\n")


def make_synthetic_chain(seed, dst_in, dst_ord):
    rng = random.Random(seed)
    n = 9
    order = rng.sample(range(1, n + 1), n)
    l0 = rng.randint(1, 50)
    o = [rng.randint(0, 100) for _ in range(n)]
    pin_p = [rng.randint(1, 50) for _ in range(n)]
    pout = [rng.randint(1, 50) for _ in range(n)]
    tokens = l0
    cost = 0
    for a in order:
        cost += pin_p[a - 1] * tokens + pout[a - 1] * o[a - 1]
        tokens += o[a - 1]
    budget = cost + rng.choice([0, 50, 5000])
    last = {}
    edges = []
    for a in order:
        ch = rng.randrange(3)
        if ch in last:
            edges.append(f"{last[ch]} {a}")
        last[ch] = a
    pin_positions = [2, 5]
    lo = [1] * n
    hi = [n] * n
    for p in pin_positions:
        a = order[p] - 1
        lo[a] = hi[a] = p + 1
    lines = [f"{n} {l0} {budget}"]
    for i in range(n):
        lines.append(f"{rng.uniform(5, 30):.3f} {o[i]} {pin_p[i]} {pout[i]}")
    for scale in (100, 1):
        for i in range(n):
            lines.append(" ".join("0" if i == j else f"{rng.random() * scale:.3f}" for j in range(n)))
    lines += [str(len(edges)), *edges]
    lines += [f"{lo[i]} {hi[i]}" for i in range(n)]
    dst_in.write_text("\n".join(lines) + "\n")
    dst_ord.write_text(" ".join(str(x) for x in order) + "\n")


def checks(files):
    with evaluate.lock():
        build("main", evaluate.RELEASE)
        build("san", evaluate.SANITIZED)
        rng = random.Random(69000)
        count = 0
        sm_in = out / "small.in"
        sm_ord = out / "small.ord"
        for file in sorted(Path("instances/small").glob("*.in"))[::3]:
            lines = file.with_suffix(".brute").read_text().splitlines()
            n = int(lines[0].split()[1])
            if not 5 <= n <= 8:
                continue
            start = next(line for line in lines if line.startswith("best_order: "))
            best_ord = [int(x) for x in start.split()[1:]]
            make_pinned_small(file, best_ord, sm_in, sm_ord, rng)
            with sm_in.open() as f:
                subprocess.run([out / "san", sm_ord, "test"], stdin=f, check=True)
            count += 1
        for seed in range(69100, 69130):
            make_synthetic_chain(seed, sm_in, sm_ord)
            with sm_in.open() as f:
                subprocess.run([out / "san", sm_ord, "test"], stdin=f, check=True)
            count += 1
        assert count >= 100, count
        print("Exhaustive pinned checks", count, flush=True)
        big = [
            next(f for f in files if family_of(f) == "uniform-chains-pin10-edge"),
            next(f for f in files if family_of(f) == "block-chains-pinned-mid"),
        ]
        for file in big:
            with file.open() as f:
                subprocess.run([out / "san", path(file, "base"), "test"], stdin=f, check=True)
        print("Large sanitizer checks", len(big), flush=True)


def run_diag(files):
    with evaluate.lock():
        for cap, dp in diag_configs:
            def one(file):
                with file.open() as f:
                    proc = subprocess.run([out / "main", path(file, "base"), "diag", str(cap), str(dp)],
                                          stdin=f, capture_output=True, text=True, check=True)
                return file, list(map(float, proc.stdout.split()))

            with ThreadPoolExecutor(8) as pool:
                rows = list(pool.map(one, files))
            groups = defaultdict(list)
            for file, vals in rows:
                fam = family_of(file)
                groups["all"].append(vals)
                if "chains" in fam:
                    groups["all_chains"].append(vals)
                groups[fam].append(vals)
            print(f"DIAG cap={cap} dp={dp} family cases gaps elig unp cov int_w int_g v2 i2 b2 g2% v3 i3 b3 g3% s")
            for name in ["uniform-chains-pin10-edge", "block-chains-pinned-mid",
                         "uniform-layers-pinned-edge", "uniform-local-pinned-tight",
                         "all_chains", "all"]:
                rs = groups[name]
                cols = list(zip(*rs))
                print(name, len(rs),
                      round(statistics.mean(cols[1]), 1),
                      round(statistics.mean(cols[2]), 1),
                      round(statistics.mean(cols[3]), 1),
                      round(statistics.mean(cols[4]), 1),
                      round(statistics.mean(cols[5]), 2),
                      f"{100 * statistics.mean(cols[6]):+.5f}%",
                      round(statistics.mean(cols[7]), 1),
                      round(statistics.mean(cols[8]), 2),
                      round(statistics.mean(cols[9]), 2),
                      f"{100 * statistics.mean(cols[10]):+.5f}%",
                      round(statistics.mean(cols[11]), 1),
                      round(statistics.mean(cols[12]), 2),
                      round(statistics.mean(cols[13]), 2),
                      f"{100 * statistics.mean(cols[14]):+.5f}%",
                      round(statistics.mean(cols[15]), 3), flush=True)


def run_arms(files):
    for name, cap, dp, max_k in arms:
        jobs = [(out / "main", [path(f, "base"), "search", str(cap), str(dp), str(max_k), "25.7", path(f, f"{name}.stats")],
                 f, path(f, name)) for f in files]
        rows = evaluate.run_all(jobs)
        with (out / f"{name}.times").open("w") as times:
            for file, r in zip(files, rows):
                assert r["valid"] == "yes" and r["clean"], (name, file, r)
                fields = path(file, f"{name}.stats").read_text().split()
                assert int(fields[-1]) == int(r["cost"].split()[0]), (name, file, fields[-1], r["cost"])
                print(file.stem, r["seconds"], file=times)
        print(name, len(rows), "valid", round(sum(float(r["points"]) for r in rows), 6),
              "max_s", round(max(r["seconds"] for r in rows), 3), flush=True)


def report(files):
    refs = {f: (score(f, path(f, "base")), score(f, path(f, "long"))) for f in files}
    print("Baselines total base", round(sum(v[0] for v in refs.values()), 6),
          "long", round(sum(v[1] for v in refs.values()), 6))
    for name, _, _, _ in arms:
        times = dict(line.split() for line in (out / f"{name}.times").read_text().splitlines())
        groups = defaultdict(list)
        for f in files:
            base, long = refs[f]
            pts = score(f, path(f, name))
            vals = list(map(float, path(f, f"{name}.stats").read_text().split()))
            delta, _, passes, im, m2, m3, bb, changed, distant, far, displaced, _ = vals
            assert pts >= base - 1e-12 and abs(base * math.exp(delta) - pts) < 1e-7, (name, f, pts, base, delta)
            row = (pts, base, long, float(times[f.stem]), passes, im, m2, m3, bb, changed, distant, far, displaced)
            fam = family_of(f)
            groups["all"].append(row)
            if "chains" in fam:
                groups["all_chains"].append(row)
            groups[fam].append(row)
        print(f"ARM {name} family cases pts vs_short% vs_long% w_s w_l mean_s max_s pass im m2 m3 bb chg d7 d15 disp")
        for gname in ["uniform-chains-pin10-edge", "block-chains-pinned-mid",
                      "uniform-layers-pinned-edge", "uniform-local-pinned-tight",
                      "all_chains", "all"]:
            rows = groups[gname]
            pts, base, long, ts, *rest = zip(*rows)
            print(gname, len(rows), round(sum(pts), 6),
                  f"{100 * (sum(pts) / sum(base) - 1):+.5f}%",
                  f"{100 * (sum(pts) / sum(long) - 1):+.5f}%",
                  sum(p > b + 1e-12 for p, b in zip(pts, base)),
                  sum(p > l + 1e-12 for p, l in zip(pts, long)),
                  round(statistics.mean(ts), 3), round(max(ts), 3),
                  *(round(statistics.mean(c), 2) for c in rest), flush=True)


if __name__ == "__main__":
    files = pinned_cases()
    if not all(path(f, s).exists() for f in files for s in ("base", "long")):
        baseline(files, out)
    checks(files)
    run_diag(files)
    run_arms(files)
    report(files)
