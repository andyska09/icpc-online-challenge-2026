import math
import statistics
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, "tools")
import evaluate
from reconstruction import baseline, cases, score

out = Path("scratch/72_vlsn_sa_synergy")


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
        print("Exhaustive Exp 72 checks", count, flush=True)
        smoke_files = [
            next(f for f in files if "s4087" in f.name),
            files[-1],
        ]
        for file in smoke_files:
            smoke_out = out / "solve_smoke.out"
            with file.open() as f, smoke_out.open("w") as so:
                subprocess.run([out / "san", "-", "solve", "0.6", "1"], stdin=f, stdout=so, check=True)
            score(file, smoke_out)
        print("Solve sanitizer smoke checks 2", flush=True)


def checks_large(files):
    with evaluate.lock():
        for file in (files[0], files[-1]):
            with file.open() as f:
                subprocess.run([out / "san", path(file, "base"), "test"], stdin=f, check=True)
        print("Large sanitizer checks 2", flush=True)


def run_paired_three_way(files):
    arms = [
        ("base", out / "v63", ["4.3"]),
        ("late_vlsn", out / "main", ["-", "solve", "4.3", "0"]),
        ("vlsn_fast_sa", out / "main", ["-", "solve", "4.3", "1"]),
    ]
    jobs = []
    meta = []
    for i, f in enumerate(files):
        rot = arms[i % 3:] + arms[:i % 3]
        for stage, solver, args in rot:
            jobs.append((solver, args, f, path(f, stage)))
            meta.append((f, stage))
    rows = evaluate.run_all(jobs)
    for (file, stage), r in zip(meta, rows):
        assert r["valid"] == "yes" and r["clean"], (stage, file, r)
    for stage, _, _ in arms:
        stage_rows = [r for (_, s), r in zip(meta, rows) if s == stage]
        with (out / f"{stage}.times").open("w") as times:
            for (file, s), r in zip(meta, rows):
                if s == stage:
                    print(file.stem, r["seconds"], file=times)
        print(stage, len(stage_rows), "valid", round(sum(float(r["points"]) for r in stage_rows), 6),
              "mean_s", round(statistics.mean(r["seconds"] for r in stage_rows), 3),
              "max_s", round(max(r["seconds"] for r in stage_rows), 3), flush=True)


def run_iter_post(files):
    jobs = [(out / "main", [path(f, "base"), "iter_post", "10.0", path(f, "iter_post.stats")], f, path(f, "iter_post"))
            for f in files]
    rows = evaluate.run_all(jobs)
    with (out / "iter_post.times").open("w") as times:
        for file, r in zip(files, rows):
            assert r["valid"] == "yes" and r["clean"], ("iter_post", file, r)
            fields = path(file, "iter_post.stats").read_text().split()
            assert int(fields[-1]) == int(r["cost"].split()[0])
            print(file.stem, r["seconds"], file=times)
    print("iter_post", len(rows), "valid", round(sum(float(r["points"]) for r in rows), 6),
          "mean_s", round(statistics.mean(r["seconds"] for r in rows), 3),
          "max_s", round(max(r["seconds"] for r in rows), 3), flush=True)


def mean_se(xs):
    m = statistics.mean(xs)
    if len(xs) < 2:
        return m, 0.0
    sd = statistics.stdev(xs)
    return m, sd / math.sqrt(len(xs))


def report(files):
    refs = {f: (score(f, path(f, "base")), score(f, path(f, "long"))) for f in files}
    sb = sum(v[0] for v in refs.values())
    sl = sum(v[1] for v in refs.values())
    print("Baselines base", round(sb, 6), "long", round(sl, 6),
          f"long_vs_base={100 * (sl / sb - 1):+.3f}%", flush=True)
    for arm in ("late_vlsn", "vlsn_fast_sa", "iter_post"):
        times = dict(line.split() for line in (out / f"{arm}.times").read_text().splitlines())
        groups = defaultdict(list)
        for f in files:
            base, lng = refs[f]
            pts = score(f, path(f, arm))
            extra = ()
            if arm == "iter_post":
                vals = list(map(float, path(f, "iter_post.stats").read_text().split()))
                delta, _, rounds, wr, cycs, mean_k, max_k, retries, sa_wins, chg, d7, d15, disp, _ = vals
                assert pts >= base - 1e-12 and abs(base * math.exp(delta) - pts) < 1e-7
                extra = (rounds, wr, cycs, mean_k, max_k, retries, sa_wins, chg, d7, d15, disp)
            row = (pts, base, lng, 100.0 * (pts / base - 1.0), float(times[f.stem]), *extra)
            groups["all"].append(row)
            groups[family_of(f)].append(row)
        print(f"ARM {arm}")
        for gname in sorted(k for k in groups if k != "all") + ["all"]:
            rows = groups[gname]
            pts, base, lng, pcts, ts, *rest = zip(*rows)
            mp, se = mean_se(pcts)
            tail = " ".join(str(round(statistics.mean(c), 2)) for c in rest)
            print(gname, len(rows), round(sum(pts), 6),
                  f"{100 * (sum(pts) / sum(base) - 1):+.5f}%",
                  f"{100 * (sum(pts) / sum(lng) - 1):+.5f}%",
                  f"{mp:+.4f}%±{se:.4f}%",
                  sum(p > b + 1e-12 for p, b in zip(pts, base)),
                  sum(p > l + 1e-12 for p, l in zip(pts, lng)),
                  round(statistics.mean(ts), 3), round(max(ts), 3), tail, flush=True)


if __name__ == "__main__":
    files = cases()
    out.mkdir(parents=True, exist_ok=True)
    if not all(path(f, "long").exists() for f in files):
        baseline(files, out)
    checks_pre(files)
    run_paired_three_way(files)
    checks_large(files)
    run_iter_post(files)
    report(files)
