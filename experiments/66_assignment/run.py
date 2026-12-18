import csv
import math
import statistics
import subprocess
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, "tools")
import evaluate

out = Path("scratch/66_assignment")


def cases():
    files = []
    for name in ["judge_like", "mirror2"]:
        folder = Path("instances") / name
        with (folder / "manifest.tsv").open() as f:
            for row in csv.DictReader(f, delimiter="\t"):
                kind = row["variant"]
                if name == "mirror2":
                    take = kind == "uniform-chains-pin10-edge"
                else:
                    take = row["N"] == "500" and ("-none-full-" not in kind or kind == "sparse-none-full-edge")
                if take:
                    files.append(folder / row["file"])
    assert len(files) == 48
    return files


def path(file, stage):
    return out / f"{file.stem}.{stage}"


def baseline(files):
    evaluate.build_solvers(out, v63="63_selective")
    for stage, seconds in [("base", "4.3"), ("long", "30")]:
        jobs = [(out / "v63", [seconds], f, path(f, stage)) for f in files]
        rows = evaluate.run_all(jobs)
        assert all(r["clean"] and r["valid"] == "yes" for r in rows)
        print(stage, len(rows), sum(float(r["points"]) for r in rows), max(r["seconds"] for r in rows), flush=True)


def checks(files):
    with evaluate.lock():
        for label, flags in [("main", evaluate.RELEASE), ("san", evaluate.SANITIZED)]:
            ok, warnings = evaluate.build(Path(__file__).with_name("main.cpp"), out / label, flags)
            if not ok or any("warning:" in line for line in warnings):
                sys.exit("\n".join(warnings))
        count = 0
        for file in sorted(Path("instances/small").glob("*.in"))[::7]:
            data = file.with_suffix(".brute").read_text()
            n = int(data.split("n: ")[1].split()[0])
            if n < 2 or n > 8:
                continue
            start = out / "small"
            start.write_text(data.split("best_order: ")[1].splitlines()[0] + "\n")
            with file.open() as f:
                subprocess.run([out / "san", start, "check", "-"], stdin=f, check=True)
            count += 1
        assert count
        print("Exhaustive checks", count, flush=True)
        for file in [files[0], files[-1]]:
            with file.open() as f, (out / "smoke.out").open("w") as order:
                subprocess.run([out / "san", path(file, "base"), "refine", "0.1"], stdin=f, stdout=order, check=True)
            score(file, out / "smoke.out")


def score(file, order, allow_budget=False):
    proc = subprocess.run([evaluate.BIN / "local_scorer", file, order], capture_output=True, text=True)
    if proc.returncode:
        assert allow_budget and "token-cost budget exceeded" in proc.stdout, (order, proc.stdout)
    return float(proc.stdout.split("points: ")[1])


def run(files, stage):
    jobs = []
    for i, f in enumerate(files):
        if stage == "project":
            jobs.append((out / "main", [path(f, "base"), "project", out / f.stem], f, path(f, "priced")))
        else:
            for start in (["base", "priced"] if i % 2 else ["priced", "base"]):
                jobs.append((out / "main", [path(f, start), "refine", "25.7"], f, path(f, start + "_end")))
    rows = evaluate.run_all(jobs)
    for job, row in zip(jobs, rows):
        assert row["clean"] and row["valid"] == "yes", (job, row)
    print(stage, len(rows), "valid, max seconds", max(r["seconds"] for r in rows), flush=True)


def compare(rows, stage, reference):
    diff = [100 * (r[stage] / r[reference] - 1) for r in rows]
    ratio = sum(r[stage] for r in rows) / sum(r[reference] for r in rows)
    se = statistics.stdev(diff) / math.sqrt(len(rows))
    print(stage, "vs", reference, f"total {100 * (ratio - 1):+.4f}% mean {statistics.mean(diff):+.4f} ± {se:.4f}",
          "wins", sum(x > 0 for x in diff), "best", round(max(diff), 4))


def report(files, refined=True):
    rows = []
    trials = []
    stages = ["base", "long", "raw", "priced"]
    if refined:
        stages += ["base_end", "priced_end"]
    for file in files:
        lines = path(file, "stats").read_text().splitlines()
        winner = int(lines[-1])
        assert len(lines) == 26 and winner in [-1, *range(1, 25)]
        trials.extend(list(map(float, s.split())) for s in lines[1:-1])
        row = {s: score(file, path(file, s), s == "raw") for s in stages}
        row["family"] = "pin10" if "pin10" in file.name else "free" if "-none-full-" in file.name else "constrained"
        row["n"] = int(file.name.split("_n")[1].split("_")[0])
        row["file"] = file.name
        row["winner"] = winner
        for stage, trial in [("raw", 0), ("priced", winner)]:
            if trial < 0:
                assert row[stage] == row["base"]
                continue
            keys = "radius token gap cycles conflicts blocked kept changed adj cost valid seconds".split()
            info = dict(zip(keys, map(float, lines[trial].split()), strict=True))
            for name in ["kept", "changed"]:
                info[name] /= row["n"] - 1
            expected = row["base"] * math.exp(info["adj"] - info["cost"]) if info["valid"] else 0
            assert abs(expected - row[stage]) < 1e-7, (file, stage, expected, row[stage])
            row[stage + "_info"] = info
        row["seconds"] = float(lines[-2].split()[-1])
        rows.append(row)
    print("Winning trials", Counter(r["winner"] for r in rows))
    for radius in [500, 96, 32, 12]:
        group = [t for t in trials if t[0] == radius or (radius == 500 and t[0] == 400)]
        print("radius", radius, "valid", sum(int(t[10]) for t in group), "of", len(group),
              "mean log adjacency change", statistics.mean(t[8] for t in group),
              "mean cost change / B", statistics.mean(t[9] for t in group))
    for group in ["all", "constrained", "pin10", "free"]:
        part = [r for r in rows if group == "all" or r["family"] == group]
        print(group, len(part), "mean reconstruction time", statistics.mean(r["seconds"] for r in part))
        for stage in stages:
            print(stage, "total points", round(sum(r[stage] for r in part), 6))
            if stage != "base":
                compare(part, stage, "base")
        for stage in ["raw", "priced"]:
            stats = [r[stage + "_info"] for r in part if stage + "_info" in r]
            if stats:
                print(stage, len(stats), {k: round(statistics.mean(s[k] for s in stats), 6) for k in stats[0]})
        if refined:
            for reference in ["long", "base_end"]:
                compare(part, "priced_end", reference)
    return rows


if __name__ == "__main__":
    files = cases()
    baseline(files)
    checks(files)
    run(files, "project")
    run(files, "refine")
    report(files)
