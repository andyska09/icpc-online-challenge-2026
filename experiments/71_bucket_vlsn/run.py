import math
import statistics
import subprocess
import sys
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, "tools")
import evaluate
from reconstruction import baseline, cases, score

out = Path("scratch/71_bucket_vlsn")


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
        print("Exhaustive VLSN checks", count, flush=True)
        smoke_files = [
            next(f for f in files if "s4087" in f.name),
            files[-1],
        ]
        for file in smoke_files:
            smoke_out = out / "hybrid_smoke.out"
            with file.open() as f, smoke_out.open("w") as so:
                subprocess.run([out / "san", "-", "hybrid", "0.4"], stdin=f, stdout=so, check=True)
            score(file, smoke_out)
        print("Hybrid sanitizer checks 2", flush=True)


def checks_large(files):
    with evaluate.lock():
        for file in (files[0], files[-1]):
            with file.open() as f:
                subprocess.run([out / "san", path(file, "base"), "test"], stdin=f, check=True)
        print("Large sanitizer checks 2", flush=True)


def run_diag(files):
    with evaluate.lock():
        def one(file):
            with file.open() as f:
                proc = subprocess.run([out / "main", path(file, "base"), "diag"],
                                      stdin=f, capture_output=True, text=True, check=True)
            return file, list(map(float, proc.stdout.split()))

        with ThreadPoolExecutor(8) as pool:
            rows = list(pool.map(one, files))
    by_fam = defaultdict(list)
    for file, vals in rows:
        by_fam[family_of(file)].append(vals)
        by_fam["all"].append(vals)
    print("DIAG family cases G pos_arcs round_ms best_k best_g% cyc_app tot_g% bb")
    for fam in sorted(k for k in by_fam if k != "all") + ["all"]:
        cols = list(zip(*by_fam[fam]))
        print(fam, len(by_fam[fam]),
              round(statistics.mean(cols[1]), 1),
              round(statistics.mean(cols[2]), 1),
              round(statistics.mean(cols[3]), 2),
              round(statistics.mean(cols[4]), 2),
              f"{100 * statistics.mean(cols[5]):+.5f}%",
              round(statistics.mean(cols[6]), 2),
              f"{100 * statistics.mean(cols[7]):+.5f}%",
              round(statistics.mean(cols[8]), 2), flush=True)


def run_paired_base_hybrid(files):
    jobs = []
    meta = []
    for i, f in enumerate(files):
        pair = [("base", out / "v63", ["4.3"]), ("hybrid4", out / "main", ["-", "hybrid", "4.3"])]
        if i % 2:
            pair.reverse()
        for stage, solver, args in pair:
            jobs.append((solver, args, f, path(f, stage)))
            meta.append((f, stage))
    rows = evaluate.run_all(jobs)
    for (file, stage), r in zip(meta, rows):
        assert r["valid"] == "yes" and r["clean"], (stage, file, r)
    for stage in ("base", "hybrid4"):
        stage_rows = [r for (_, s), r in zip(meta, rows) if s == stage]
        with (out / f"{stage}.times").open("w") as times:
            for (file, s), r in zip(meta, rows):
                if s == stage:
                    print(file.stem, r["seconds"], file=times)
        print(stage, len(stage_rows), "valid", round(sum(float(r["points"]) for r in stage_rows), 6),
              "max_s", round(max(r["seconds"] for r in stage_rows), 3), flush=True)


def run_post(files):
    post_jobs = [(out / "main", [path(f, "base"), "post", "25.7", path(f, "post.stats")], f, path(f, "post"))
                 for f in files]
    rows = evaluate.run_all(post_jobs)
    with (out / "post.times").open("w") as times:
        for file, r in zip(files, rows):
            assert r["valid"] == "yes" and r["clean"], ("post", file, r)
            fields = path(file, "post.stats").read_text().split()
            assert int(fields[-1]) == int(r["cost"].split()[0])
            print(file.stem, r["seconds"], file=times)
    print("post", len(rows), "valid", round(sum(float(r["points"]) for r in rows), 6),
          "max_s", round(max(r["seconds"] for r in rows), 3), flush=True)


def report(files):
    refs = {f: (score(f, path(f, "base")), score(f, path(f, "long"))) for f in files}
    print("Baselines base", round(sum(v[0] for v in refs.values()), 6),
          "long", round(sum(v[1] for v in refs.values()), 6))
    for arm in ("post", "hybrid4"):
        times = dict(line.split() for line in (out / f"{arm}.times").read_text().splitlines())
        groups = defaultdict(list)
        for f in files:
            base, long = refs[f]
            pts = score(f, path(f, arm))
            extra = ()
            if arm == "post":
                vals = list(map(float, path(f, "post.stats").read_text().split()))
                delta, _, rounds, wr, cycs, mean_k, max_k, retries, chg, d7, d15, disp, _ = vals
                assert pts >= base - 1e-12 and abs(base * math.exp(delta) - pts) < 1e-7
                extra = (rounds, wr, cycs, mean_k, max_k, retries, chg, d7, d15, disp)
            row = (pts, base, long, float(times[f.stem]), *extra)
            groups["all"].append(row)
            groups[family_of(f)].append(row)
        print(f"ARM {arm}")
        for gname in sorted(k for k in groups if k != "all") + ["all"]:
            rows = groups[gname]
            pts, base, long, ts, *rest = zip(*rows)
            tail = " ".join(str(round(statistics.mean(c), 2)) for c in rest)
            print(gname, len(rows), round(sum(pts), 6),
                  f"{100 * (sum(pts) / sum(base) - 1):+.5f}%",
                  f"{100 * (sum(pts) / sum(long) - 1):+.5f}%",
                  sum(p > b + 1e-12 for p, b in zip(pts, base)),
                  sum(p > l + 1e-12 for p, l in zip(pts, long)),
                  round(statistics.mean(ts), 3), round(max(ts), 3), tail, flush=True)


if __name__ == "__main__":
    files = cases()
    if not all(path(f, "long").exists() for f in files):
        baseline(files, out)
    out.mkdir(parents=True, exist_ok=True)
    checks_pre(files)
    run_paired_base_hybrid(files)
    checks_large(files)
    run_diag(files)
    run_post(files)
    report(files)
