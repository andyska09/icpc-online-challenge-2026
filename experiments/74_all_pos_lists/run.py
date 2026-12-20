import math
import statistics
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, "tools")
import evaluate
from reconstruction import baseline, cases, score

out = Path("scratch/74_all_pos_lists")

ARMS = [
    ("base", "v63", ["4.3"]),
    ("sa_all_raw", "main", ["-", "solve", "4.3", "0", "0"]),
    ("sa_all_hyb", "main", ["-", "solve", "4.3", "1", "0"]),
    ("vlsn85_raw", "main", ["-", "solve", "4.3", "0", "85"]),
    ("vlsn80_hyb", "main", ["-", "solve", "4.3", "1", "80"]),
]


def path(file, stage):
    return out / f"{file.stem}.{stage}"


def family_of(file):
    return file.stem.rsplit("_n", 1)[0].removeprefix("plain_")


def build(name, flags):
    ok, errors = evaluate.build(Path(__file__).with_name("main.cpp"), out / name, flags)
    if not ok or any("warning:" in line for line in errors):
        sys.exit("\n".join(errors))


def checks_pre(files):
    with evaluate.lock():
        build("main", evaluate.RELEASE)
        build("san", evaluate.SANITIZED)
        evaluate.build_solvers(out, v63="63_selective")
        count = 0
        sm_ord = out / "small.ord"
        for file in sorted(Path("instances/small").glob("*.in"))[::4]:
            lines = file.with_suffix(".brute").read_text().splitlines()
            n = int(lines[0].split()[1])
            if not 3 <= n <= 8:
                continue
            start = next(line for line in lines if line.startswith("best_order: "))
            sm_ord.write_text(" ".join(start.split()[1:]) + "\n")
            with file.open() as f:
                subprocess.run([out / "san", sm_ord, "test"], stdin=f, check=True)
            count += 1
        assert count >= 100, count
        print("Exhaustive Exp 74 checks", count, flush=True)
        smoke_files = [
            next(f for f in files if "s4087" in f.name),
            next(f for f in files if "s4141" in f.name),
        ]
        smoke_out = out / "solve_smoke.out"
        for cfg in (("0", "85"), ("1", "80")):
            for file in smoke_files:
                with file.open() as f, smoke_out.open("w") as so:
                    subprocess.run([out / "san", "-", "solve", "0.6", cfg[0], cfg[1]], stdin=f, stdout=so, check=True)
                score(file, smoke_out)
        print("Solve sanitizer smoke checks 4", flush=True)


def checks_large(files):
    with evaluate.lock():
        large_files = [
            next(f for f in files if "s4087" in f.name),
            next(f for f in files if "s4141" in f.name),
        ]
        for file in large_files:
            with file.open() as f:
                subprocess.run([out / "san", path(file, "base"), "test"], stdin=f, check=True)
        print("Large sanitizer checks 2", flush=True)


def run_paired_five_way(files):
    jobs = []
    meta = []
    k = len(ARMS)
    for i, f in enumerate(files):
        rot = ARMS[i % k:] + ARMS[:i % k]
        for stage, bin_name, args in rot:
            jobs.append((out / bin_name, args, f, path(f, stage)))
            meta.append((f, stage))
    rows = evaluate.run_all(jobs)
    for (file, stage), r in zip(meta, rows):
        assert r["valid"] == "yes" and r["clean"], (stage, file, r)
    for stage, _, _ in ARMS:
        stage_rows = [r for (_, s), r in zip(meta, rows) if s == stage]
        with (out / f"{stage}.times").open("w") as times:
            for (file, s), r in zip(meta, rows):
                if s == stage:
                    print(file.stem, r["seconds"], file=times)
        max_s = max(r["seconds"] for r in stage_rows)
        print(stage, len(stage_rows), "valid", round(sum(float(r["points"]) for r in stage_rows), 6),
              "mean_s", round(statistics.mean(r["seconds"] for r in stage_rows), 3),
              "max_s", round(max_s, 3), flush=True)


def mean_se(xs):
    m = statistics.mean(xs)
    if len(xs) < 2:
        return m, 0.0
    return m, statistics.stdev(xs) / math.sqrt(len(xs))


def report(files):
    refs = {f: (score(f, path(f, "base")), score(f, path(f, "long"))) for f in files}
    sb = sum(v[0] for v in refs.values())
    sl = sum(v[1] for v in refs.values())
    print("Baselines base", round(sb, 6), "long", round(sl, 6),
          f"long_vs_base={100 * (sl / sb - 1):+.3f}%", flush=True)
    arm_names = [a[0] for a in ARMS[1:]]
    data = {}
    times = {}
    for arm in arm_names:
        times[arm] = dict(line.split() for line in (out / f"{arm}.times").read_text().splitlines())
        data[arm] = {f: score(f, path(f, arm)) for f in files}
    base_times = dict(line.split() for line in (out / "base.times").read_text().splitlines())
    print("OVERALL")
    bt = [float(v) for v in base_times.values()]
    print(f"base       {sb:11.6f} +0.00000% {100 * (sb / sl - 1):+9.5f}% — — — {statistics.mean(bt):.3f} {max(bt):.3f}")
    print(f"long       {sl:11.6f} {100 * (sl / sb - 1):+9.5f}% +0.00000% — — — — —")
    for arm in arm_names:
        pts = [data[arm][f] for f in files]
        bpts = [refs[f][0] for f in files]
        lpts = [refs[f][1] for f in files]
        pcts = [100.0 * (p / b - 1.0) for p, b in zip(pts, bpts)]
        mp, se = mean_se(pcts)
        ts = [float(times[arm][f.stem]) for f in files]
        w4 = sum(p > b + 1e-12 for p, b in zip(pts, bpts))
        w30 = sum(p > l + 1e-12 for p, l in zip(pts, lpts))
        print(f"{arm:10s} {sum(pts):11.6f} {100 * (sum(pts) / sb - 1):+9.5f}% {100 * (sum(pts) / sl - 1):+9.5f}% "
              f"{mp:+.4f}%±{se:.4f}% {w4:2d} {w30:2d} {statistics.mean(ts):.3f} {max(ts):.3f}", flush=True)
    fams = defaultdict(list)
    for f in files:
        fams[family_of(f)].append(f)
    print("FAMILY_TABLE (vs 4.3 s / wins vs 30 s)")
    hdr = f"{'family':28s} {'n':>2s}" + "".join(f" {a:>16s}" for a in arm_names)
    print(hdr)
    for fam in sorted(fams):
        fs = fams[fam]
        fb = sum(refs[f][0] for f in fs)
        line = f"{fam:28s} {len(fs):2d}"
        for arm in arm_names:
            fp = sum(data[arm][f] for f in fs)
            w30 = sum(data[arm][f] > refs[f][1] + 1e-12 for f in fs)
            line += f" {100 * (fp / fb - 1):+9.5f}% ({w30:2d})"
        print(line, flush=True)
    print("FAMILY_TABLE (vs 30 s / wins vs 4.3 s)")
    print(hdr)
    for fam in sorted(fams):
        fs = fams[fam]
        fl = sum(refs[f][1] for f in fs)
        line = f"{fam:28s} {len(fs):2d}"
        for arm in arm_names:
            fp = sum(data[arm][f] for f in fs)
            w4 = sum(data[arm][f] > refs[f][0] + 1e-12 for f in fs)
            line += f" {100 * (fp / fl - 1):+9.5f}% ({w4:2d})"
        print(line, flush=True)


if __name__ == "__main__":
    files = cases()
    out.mkdir(parents=True, exist_ok=True)
    if not all(path(f, "long").exists() for f in files):
        baseline(files, out)
    checks_pre(files)
    run_paired_five_way(files)
    checks_large(files)
    report(files)
