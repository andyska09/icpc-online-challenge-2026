# /// script
# requires-python = ">=3.11"
# dependencies = ["numpy"]
# ///
"""Generate the 100-instance Probe-calibrated mirror3 benchmark in instances/mirror3.

uv run tools/gen_mirror3.py [--one] [--out DIR]
"""
import argparse
import csv
import math
import subprocess
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
PROBE1 = ROOT / "scratch/bin/probe1"
PROBE2 = ROOT / "scratch/bin/probe2"
PROBE3 = ROOT / "scratch/bin/probe3"
MAX_BUDGET = 10**15

SPECS = [
    (1,  "F3", 310, "<=N",  "sparse_dag",  "wide_nopin", 0, 0.72, 0.00, "unif_SR",  0.56, "Qhi"),
    (2,  "F3", 400, "<=N",  "sparse_dag",  "wide_nopin", 1, 0.50, 0.00, "unif_SR",  0.70, "Qlo"),
    (3,  "F4", 496, "<=N",  "sparse_tree", "mixed_pin",  3, 0.50, 0.008,"unif_SR",  0.84, "Qhi"),
    (4,  "F3", 354, "<=N",  "sparse_tree", "wide_nopin", 1, 0.52, 0.00, "unif_SR",  0.96, "Qhi"),
    (5,  "F5", 452, "<=8N", "dense_dag",   "wide_nopin", 2, 0.30, 0.00, "unif_SR",  0.97, "Qhi"),
    (6,  "F2", 500, "<=N",  "sparse_tree", "wide_nopin", 1, 0.52, 0.00, "sparse_S2",0.72, "Qmd"),
    (7,  "F4", 130, "<=N",  "sparse_dag",  "mixed_pin",  4, 0.45, 0.09, "unif_SR",  0.91, "Qhi"),
    (8,  "F6", 320, "<=3N", "dense_dag",   "wide_nopin", 2, 0.30, 0.00, "skew_R",   0.83, "Qlo"),
    (9,  "F4", 290, "<=N",  "sparse_dag",  "mixed_pin",  3, 0.48, 0.025,"unif_SR",  0.91, "Qlo"),
    (10, "F1", 492, "<=N",  "sparse_tree", "wide_nopin", 1, 0.52, 0.00, "sparse_S1",0.58, "Qxs"),
    (11, "F3", 252, "<=N",  "sparse_dag",  "wide_nopin", 1, 0.50, 0.00, "unif_SR",  0.56, "Qhi"),
    (12, "F5", 454, ">8N",  "dense_dag",   "wide_nopin", 2, 0.30, 0.00, "unif_SR",  0.97, "Qlo"),
    (13, "F6", 492, "<=N",  "sparse_tree", "wide_nopin", 1, 0.52, 0.00, "corr_SR",  0.60, "Qtop"),
    (14, "F3", 380, "<=N",  "sparse_tree", "wide_nopin", 1, 0.52, 0.00, "unif_SR",  0.56, "Qhi"),
    (15, "F3", 475, "<=N",  "sparse_tree", "wide_nopin", 0, 0.72, 0.00, "unif_SR",  0.70, "Qhi"),
    (16, "F4", 202, "<=N",  "sparse_dag",  "mixed_pin",  3, 0.48, 0.025,"unif_SR",  0.83, "Qhi"),
    (17, "F3", 420, "<=N",  "sparse_tree", "wide_nopin", 1, 0.52, 0.00, "unif_SR",  0.91, "Qhi"),
    (18, "F5", 500, "<=8N", "dense_dag",   "mixed_pin",  3, 0.38, 0.008,"unif_SR",  0.97, "Qlo"),
    (19, "F2", 320, "<=N",  "sparse_dag",  "wide_nopin", 1, 0.50, 0.00, "sparse_S2",0.72, "Qmd"),
    (20, "F4", 67,  "<=N",  "sparse_dag",  "mixed_pin",  5, 0.40, 0.21, "unif_SR",  0.91, "Qhi"),
    (21, "F6", 358, "<=3N", "dense_dag",   "wide_nopin", 2, 0.30, 0.00, "skew_R",   0.83, "Qhi"),
    (22, "F4", 442, "<=N",  "sparse_dag",  "mixed_pin",  3, 0.48, 0.025,"unif_SR",  0.91, "Qhi"),
    (23, "F1", 492, "<=N",  "sparse_tree", "wide_nopin", 1, 0.52, 0.00, "sparse_S1b",0.58,"Qxs"),
    (24, "F3", 130, "<=N",  "sparse_dag",  "wide_nopin", 1, 0.50, 0.00, "unif_SR",  0.56, "Qlo"),
    (25, "F5", 480, ">8N",  "dense_dag",   "wide_nopin", 2, 0.30, 0.00, "unif_SR",  0.97, "Qhi"),
]


def log_uniform(rng, lo, hi, size):
    return np.exp(rng.uniform(np.log(lo), np.log(hi), size))


def tighten_py(n, edges, lo, hi):
    succ = [[] for _ in range(n)]
    pred = [[] for _ in range(n)]
    for u, v in edges:
        succ[u].append(v)
        pred[v].append(u)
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
    lo2 = lo.copy()
    hi2 = hi.copy()
    for u in tp:
        for v in succ[u]:
            if lo2[u] + 1 > lo2[v]:
                lo2[v] = lo2[u] + 1
    for u in reversed(tp):
        for v in succ[u]:
            if hi2[v] - 1 < hi2[u]:
                hi2[u] = hi2[v] - 1
    return lo2, hi2, tp, succ, pred


def dag_stats(n, edges):
    raw_out = [0] * n
    raw_in = [0] * n
    for u, v in edges:
        raw_out[u] += 1
        raw_in[v] += 1
    mo, mi = max(raw_out), max(raw_in)
    succ = [[] for _ in range(n)]
    pred = [[] for _ in range(n)]
    for u, v in edges:
        succ[u].append(v)
        pred[v].append(u)
    deg = [len(pred[v]) for v in range(n)]
    dp = [1] * n
    tp = [v for v in range(n) if deg[v] == 0]
    k = 0
    while k < len(tp):
        u = tp[k]
        k += 1
        for v in succ[u]:
            if dp[u] + 1 > dp[v]:
                dp[v] = dp[u] + 1
            deg[v] -= 1
            if deg[v] == 0:
                tp.append(v)
    l_dag = max(dp)
    reach = [0] * n
    for u in reversed(tp):
        rm = 0
        for v in succ[u]:
            rm |= reach[v] | (1 << v)
        reach[u] = rm
    tc = sum(r.bit_count() for r in reach)
    dens = tc / (0.5 * n * (n - 1)) if n >= 2 else 0.0
    if mo <= 1 and mi <= 1:
        c = "chains"
    elif l_dag <= 4:
        c = "shallow<=4"
    elif l_dag <= 12 and dens >= 0.15:
        c = "layers"
    elif 4 * l_dag > n:
        c = "deep>N/4"
    elif (mo <= 2 and mi <= 2) or dens < 0.03:
        c = "sparse_tree"
    elif dens < 0.15:
        c = "sparse_dag"
    else:
        c = "dense_dag"
    return c, l_dag, dens, mo, mi


def sample_dag(rng, n, m_bucket, c_dag):
    if m_bucket == "<=N":
        m = int(round(rng.uniform(0.68, 0.92) * n))
    elif m_bucket == "<=3N":
        m = int(round(rng.uniform(2.65, 2.98) * n))
    elif m_bucket == "<=8N":
        m = int(round(rng.uniform(4.5, 6.8) * n))
    else:
        m = min(5000, int(round(rng.uniform(8.8, 10.2) * n)))

    for attempt in range(40):
        edges = set()
        if c_dag == "sparse_tree":
            max_span = max(8, int(n * 0.25))
            tries = 0
            while len(edges) < m and tries < 20000:
                tries += 1
                u = int(rng.integers(0, n - 1))
                d = int(rng.integers(1, min(max_span, n - 1 - u) + 1))
                v = u + d
                edges.add((u, v))
            if len(edges) < m:
                continue
            out_d = [0] * n
            in_d = [0] * n
            for u, v in edges:
                out_d[u] += 1
                in_d[v] += 1
            if max(out_d) <= 1 and max(in_d) <= 1:
                continue
            pairs = sorted(edges)
            if len(pairs) > m:
                pairs = pairs[:m]
            c_got, l_dag, dens, mo, mi = dag_stats(n, pairs)
            if c_got == "sparse_tree":
                return pairs
            c_deg = 2
            edges = set()
            out_d = [0] * n
            in_d = [0] * n
            tries = 0
            while len(edges) < m and tries < 40000:
                tries += 1
                u = int(rng.integers(0, n - 1))
                if out_d[u] >= c_deg:
                    continue
                v = int(rng.integers(u + 1, n))
                if in_d[v] >= c_deg or (u, v) in edges:
                    continue
                edges.add((u, v))
                out_d[u] += 1
                in_d[v] += 1
            if len(edges) == m:
                pairs = sorted(edges)
                c_got, _, _, _, _ = dag_stats(n, pairs)
                if c_got == "sparse_tree":
                    return pairs
        elif c_dag == "sparse_dag":
            m_use = int(round(rng.uniform(0.88, 1.00) * n))
            n_hub = min(max(5, int(n * 0.04)), 20)
            hubs = sorted(rng.choice(n, n_hub, replace=False).tolist())
            for a, b in zip(hubs, hubs[1:]):
                edges.add((a, b))
            hub_prob = 0.72 + 0.05 * (attempt % 5)
            tries = 0
            while len(edges) < m_use and tries < 60000:
                tries += 1
                if rng.random() < hub_prob:
                    h = hubs[int(rng.integers(0, len(hubs)))]
                    if rng.random() < 0.5 and h > 0:
                        u, v = int(rng.integers(0, h)), h
                    elif h < n - 1:
                        u, v = h, int(rng.integers(h + 1, n))
                    else:
                        continue
                else:
                    u = int(rng.integers(0, n - 1))
                    v = int(rng.integers(u + 1, n))
                edges.add((u, v))
            if len(edges) == m_use:
                pairs = sorted(edges)
                c_got, _, _, _, _ = dag_stats(n, pairs)
                if c_got == "sparse_dag":
                    return pairs
        else:
            if m_bucket == "<=3N":
                n_hub = min(max(6, int(n * 0.05)), 20)
                hubs = sorted(rng.choice(n, n_hub, replace=False).tolist())
                for a, b in zip(hubs, hubs[1:]):
                    edges.add((a, b))
            tries = 0
            while len(edges) < m and tries < 100000:
                tries += 1
                if m_bucket == "<=3N" and rng.random() < 0.35:
                    h = hubs[int(rng.integers(0, len(hubs)))]
                    if rng.random() < 0.5 and h > 0:
                        edges.add((int(rng.integers(0, h)), h))
                    elif h < n - 1:
                        edges.add((h, int(rng.integers(h + 1, n))))
                else:
                    a = rng.integers(0, n, 2000)
                    b = rng.integers(0, n, 2000)
                    for x, y in zip(a, b):
                        if x != y:
                            u, v = (int(x), int(y)) if x < y else (int(y), int(x))
                            edges.add((u, v))
                            if len(edges) >= m:
                                break
            if len(edges) == m:
                pairs = sorted(edges)
                c_got, _, _, _, _ = dag_stats(n, pairs)
                if c_got == "dense_dag":
                    return pairs
    raise RuntimeError(f"failed to generate DAG n={n} m={m} c_dag={c_dag}")


def sample_intervals(rng, n, edges, win_kind, d_target, w_frac_target, pin_share):
    pos = np.arange(n)
    scale = 0.85 if d_target == 0 else (0.78 if d_target == 1 else (0.45 if d_target == 2 else 0.6))
    for _ in range(80):
        half = max(2, int(round(scale * n)))
        dL = rng.integers(0, half + 1, n)
        dR = rng.integers(0, half + 1, n)
        if d_target == 0:
            dL = np.maximum(dL, n // 3)
            dR = np.maximum(dR, n // 3)
        elif d_target == 1:
            dL = np.maximum(dL, n // 5)
            dR = np.maximum(dR, n // 5)
        lo = np.maximum(0, pos - dL)
        hi = np.minimum(n - 1, pos + dR)
        for i in range(n):
            if lo[i] == hi[i]:
                if hi[i] < n - 1:
                    hi[i] += 1
                elif lo[i] > 0:
                    lo[i] -= 1
        if win_kind == "mixed_pin":
            k_pin = max(1, int(round(pin_share * n)))
            pick = rng.choice(n, k_pin, replace=False)
            lo[pick] = pos[pick]
            hi[pick] = pos[pick]
        lo_t, hi_t, _, _, _ = tighten_py(n, edges, lo, hi)
        pn = int(np.sum(lo_t == hi_t))
        mwf = float(np.mean(hi_t - lo_t + 1) / n)
        raw_full = int(np.sum((lo == 0) & (hi == n - 1)))
        raw_pin = int(np.sum(lo == hi))
        if raw_full == n:
            scale *= 0.88
            continue
        if win_kind == "wide_nopin":
            if raw_pin > 0:
                continue
            if pn > 0:
                scale = min(1.0, scale * 1.15)
                continue
            if d_target == 0 and mwf > 0.65:
                return lo, hi
            if d_target == 1 and 0.35 < mwf <= 0.65:
                return lo, hi
            if d_target == 2 and mwf <= 0.35:
                return lo, hi
            if d_target == 0:
                scale = min(1.0, scale * 1.15)
            elif d_target == 1:
                scale = min(1.0, scale * (1.15 if mwf <= 0.35 else 0.85))
            else:
                scale *= 0.85
        else:
            if raw_pin == 0 or raw_full + raw_pin == n:
                continue
            if d_target == 3 and 0 < pn and 20 * pn <= n:
                return lo, hi
            if d_target == 4 and 20 * pn > n and 20 * pn <= 3 * n:
                return lo, hi
            if d_target == 5 and 20 * pn > 3 * n:
                return lo, hi
            if pn > 0:
                if d_target == 3 and 20 * pn > n:
                    pin_share *= 0.7
                elif d_target == 4 and 20 * pn <= n:
                    pin_share *= 1.3
                elif d_target == 4 and 20 * pn > 3 * n:
                    pin_share *= 0.8
                elif d_target == 5:
                    pin_share *= 1.25
    lo_t, hi_t, _, _, _ = tighten_py(n, edges, lo, hi)
    if win_kind == "wide_nopin" and np.any(lo_t == hi_t):
        lo = np.zeros(n, dtype=np.int64)
        hi = np.full(n, n - 1, dtype=np.int64)
        lo[0] = 0
        hi[0] = max(1, n - 2)
    return lo, hi


def sample_matrices(rng, n, mat_kind, q_kind, planted):
    if q_kind == "Qxs":
        q = rng.uniform(0, 8, n)
    elif q_kind == "Qlo":
        q = rng.uniform(0, 22, n)
    elif q_kind == "Qmd":
        q = rng.uniform(10, 55, n)
    elif q_kind == "Qtop":
        q = rng.uniform(50, 95, n)
    else:
        q = rng.uniform(25, 85, n)

    if mat_kind == "unif_SR":
        s = rng.uniform(0, 100, (n, n))
        r = rng.uniform(0, 1, (n, n))
    elif mat_kind == "sparse_S1":
        s = np.zeros((n, n))
        bg = rng.random((n, n)) < 0.25
        s[bg] = rng.uniform(0, 6, bg.sum())
        good = rng.random((n, n)) < min(0.12, 10.0 / n)
        s[good] = rng.uniform(72, 100, good.sum())
        for k in range(n - 1):
            if rng.random() < 0.75:
                s[k, k + 1] = rng.uniform(80, 100)
        r = rng.uniform(0, 1, (n, n))
    elif mat_kind == "sparse_S1b":
        s = rng.uniform(0, 2, (n, n))
        good = rng.random((n, n)) < 0.14
        s[good] = rng.uniform(82, 100, good.sum())
        for k in range(n - 1):
            if rng.random() < 0.75:
                s[k, k + 1] = rng.uniform(85, 100)
        r = rng.uniform(0, 1, (n, n))
    elif mat_kind == "sparse_S2":
        s = rng.uniform(0, 10, (n, n))
        good = rng.random((n, n)) < 0.25
        s[good] = rng.uniform(85, 100, good.sum())
        for k in range(n - 1):
            if rng.random() < 0.65:
                s[k, k + 1] = rng.uniform(85, 100)
        r = rng.uniform(0, 1, (n, n))
    elif mat_kind == "skew_R":
        s = rng.uniform(0, 100, (n, n))
        r = rng.uniform(0, 0.18, (n, n))
        hi = rng.random((n, n)) < 0.08
        r[hi] = rng.uniform(0.4, 1.0, hi.sum())
    elif mat_kind == "corr_SR":
        s = rng.uniform(0, 100, (n, n))
        r = np.clip(s / 100.0 + rng.normal(0, 0.12, (n, n)), 0.0, 1.0)
    else:
        raise ValueError(mat_kind)

    np.fill_diagonal(s, 0.0)
    np.fill_diagonal(r, 0.0)
    return q, s, r


def build_order_py(n, succ, pred, lo, hi, o, pin):
    w = [len(pred[v]) for v in range(n)]
    pl = [False] * n
    ord_ = []
    for k in range(n):
        due = [0] * n
        for v in range(n):
            if not pl[v]:
                due[hi[v]] += 1
        last = n - 1
        run = 0
        for b in range(k, n):
            run += due[b]
            if run == b - k + 1:
                last = b
                break
        best = -1
        for v in range(n):
            if pl[v] or w[v] or lo[v] > k or hi[v] > last:
                continue
            if best < 0:
                best = v
            else:
                lhs = int(o[v]) * int(pin[best])
                rhs = int(o[best]) * int(pin[v])
                if lhs < rhs or (lhs == rhs and hi[v] < hi[best]):
                    best = v
        if best < 0:
            best = next(v for v in range(n) if not pl[v])
        pl[best] = True
        ord_.append(best)
        for u in succ[best]:
            w[u] -= 1
    return ord_


def cost_of_py(ord_, l0, o, pin, pout):
    tk = int(l0)
    c = 0
    for a in ord_:
        c += int(pin[a]) * tk + int(pout[a]) * int(o[a])
        tk += int(o[a])
    return c


def reals(x, hi, trim):
    x = np.minimum(np.round(x, 3), hi)
    text = np.char.mod("%.3f", np.where(x > 0, x, 0.0))
    return np.char.rstrip(np.char.rstrip(text, "0"), ".") if trim else text


def write_instance(path, n, l0, budget, q, o, pin, pout, s, r, edges, lo, hi, trim):
    qt, st_, rt = reals(q, 100, trim), reals(s, 100, trim), reals(r, 1, trim)
    lines = [f"{n} {l0} {budget}"]
    lines += [f"{qt[i]} {int(o[i])} {int(pin[i])} {int(pout[i])}" for i in range(n)]
    lines += [" ".join(row) for row in st_]
    lines += [" ".join(row) for row in rt]
    lines += [str(len(edges))] + [f"{u + 1} {v + 1}" for u, v in edges]
    lines += [f"{int(lo[i]) + 1} {int(hi[i]) + 1}" for i in range(n)]
    path.write_text("\n".join(lines) + "\n")


def make_one(spec, seed, out_path):
    test_id, fam, n, m_b, c_dag, win_kind, d_win, w_frac, pin_sh, mat_kind, cb_target, q_kind = spec
    rng = np.random.default_rng(seed)
    trim = (seed % 2 == 1)

    edges_p = sample_dag(rng, n, m_b, c_dag)
    lo_p, hi_p = sample_intervals(rng, n, edges_p, win_kind, d_win, w_frac, pin_sh)

    planted = rng.permutation(n)
    inv_p = np.empty(n, dtype=np.int64)
    inv_p[planted] = np.arange(n)

    q_p, s_p, r_p = sample_matrices(rng, n, mat_kind, q_kind, planted)
    o_p = np.rint(rng.uniform(700, 1800, n)).astype(np.int64)
    pin_p = np.rint(rng.uniform(160, 320, n)).astype(np.int64)
    pout_p = np.rint(rng.uniform(160, 320, n)).astype(np.int64)
    l0 = int(np.clip(np.rint(rng.uniform(8000, 30000, 1))[0], 1, 200000))

    q = np.empty(n)
    o = np.empty(n, dtype=np.int64)
    pin = np.empty(n, dtype=np.int64)
    pout = np.empty(n, dtype=np.int64)
    lo = np.empty(n, dtype=np.int64)
    hi = np.empty(n, dtype=np.int64)
    q[planted] = q_p
    o[planted] = o_p
    pin[planted] = pin_p
    pout[planted] = pout_p
    lo[planted] = lo_p
    hi[planted] = hi_p

    s = np.zeros((n, n))
    r = np.zeros((n, n))
    idx = np.ix_(planted, planted)
    s[idx] = s_p
    r[idx] = r_p

    edges = [(int(planted[u]), int(planted[v])) for u, v in edges_p]
    rng.shuffle(edges)

    lo_t, hi_t, _, succ, pred = tighten_py(n, edges, lo, hi)
    ord_b = build_order_py(n, succ, pred, lo_t, hi_t, o, pin)
    c_build = cost_of_py(ord_b, l0, o, pin, pout)
    budget = min(MAX_BUDGET, max(c_build, int(round(c_build / cb_target))))

    write_instance(out_path, n, l0, budget, q, o, pin, pout, s, r, edges, lo, hi, trim)
    return {
        "file": out_path.name,
        "test": test_id,
        "family": fam,
        "variant": f"{mat_kind}-{c_dag}-{win_kind}-{d_win}",
        "N": n,
        "M": len(edges),
        "budget": f"{c_build / budget:.3f}",
        "seed": seed,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--one", action="store_true")
    parser.add_argument("--out", type=Path, default=ROOT / "instances/mirror3")
    args = parser.parse_args()

    args.out.mkdir(parents=True, exist_ok=True)
    copies = 1 if args.one else 4
    rows = []
    for spec in SPECS:
        t = spec[0]
        for k in range(copies):
            seed = 77000 + (t - 1) * 4 + k
            name = f"{spec[1]}_t{t:02d}_n{spec[2]}_s{seed}.in"
            rows.append(make_one(spec, seed, args.out / name))
    manifest = args.out / "manifest.tsv"
    with manifest.open("w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0]), delimiter="\t")
        w.writeheader()
        w.writerows(rows)
    print(f"Wrote {len(rows)} instances to {args.out}")


if __name__ == "__main__":
    main()
