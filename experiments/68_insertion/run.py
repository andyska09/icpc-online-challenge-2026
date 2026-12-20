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

out = Path("scratch/68_insertion")
widths = (8, 12, 16)


def path(file, stage):
    return out / f"{file.stem}.{stage}"


def build(name, flags):
    ok, errors = evaluate.build(Path(__file__).with_name("main.cpp"), out / name, flags)
    if not ok or any("warning:" in line for line in errors):
        sys.exit("\n".join(errors))


def cover(file):
    with file.open() as f, path(file, "cover").open("w") as data:
        subprocess.run([out / "main", path(file, "base"), "cover"], stdin=f, stdout=data, check=True)


def coverage(files):
    stats = defaultdict(list)
    passed = 0
    for file in files:
        rows = defaultdict(list)
        for line in path(file, "cover").read_text().splitlines():
            width, share, n, removed, active, targets, kept, far = map(int, line.split())
            rows[width, share].append((100 * removed / n, 100 * active / n, targets, kept, far))
        assert len(rows) == 9 and all(len(r) == 8 for r in rows.values())
        means = {k: list(map(statistics.mean, zip(*r))) for k, r in rows.items()}
        for k, values in means.items():
            stats[k].append(values)
        passed += max(v[1] for v in means.values()) >= 20
    print("width share removed% active% targets kept far cases")
    for k, rows in sorted(stats.items()):
        print(*k, *(round(statistics.mean(c), 3) for c in zip(*rows)), sum(r[1] >= 20 for r in rows))
    print("Pass", passed, "of", len(files), flush=True)
    return 2 * passed >= len(files)


def screen(files):
    with evaluate.lock():
        build("main", evaluate.RELEASE)
        with ThreadPoolExecutor(8) as pool:
            list(pool.map(cover, files))
        return coverage(files)


def checks(files):
    with evaluate.lock():
        build("san", evaluate.SANITIZED)
        count = 0
        for file in sorted(Path("instances/small").glob("*.in"))[::7]:
            lines = file.with_suffix(".brute").read_text().splitlines()
            if not 2 <= int(lines[0].split()[1]) <= 8:
                continue
            start = next(line for line in lines if line.startswith("best_order: "))
            (out / "small").write_text(" ".join(start.split()[1:]))
            with file.open() as f:
                subprocess.run([out / "san", out / "small", "test"], stdin=f, check=True)
            count += 1
        assert count
        print("Exhaustive cases", count, flush=True)
        for file in (files[0], files[-1]):
            with file.open() as f:
                subprocess.run([out / "san", path(file, "base"), "test"], stdin=f, check=True)


def run(files):
    for w in widths:
        jobs = [(out / "main", [path(f, "base"), str(w), "25.7", path(f, f"{w}.stats")], f, path(f, w))
                for f in files]
        rows = evaluate.run_all(jobs)
        with (out / f"{w}.times").open("w") as times:
            for file, r in zip(files, rows):
                assert r["valid"] == "yes" and r["clean"], (file, r)
                fields = path(file, f"{w}.stats").read_text().split()
                assert int(fields[-1]) == int(r["cost"].split()[0])
                print(file.stem, r["seconds"], file=times)
        print(w, len(rows), "valid", sum(float(r["points"]) for r in rows),
              "max seconds", max(r["seconds"] for r in rows), flush=True)


def report(files):
    references = {f: (score(f, path(f, "base")), score(f, path(f, "long"))) for f in files}
    print("Baselines", *map(sum, zip(*references.values())))
    for w in widths:
        times = dict(line.split() for line in (out / f"{w}.times").read_text().splitlines())
        groups = defaultdict(list)
        for f in files:
            base, long = references[f]
            points = score(f, path(f, w))
            delta, _, passes, wins, budget, hits, moved, changed, distant, far, displaced, _ = map(
                float, path(f, f"{w}.stats").read_text().split())
            assert points >= base and abs(base * math.exp(delta) - points) < 1e-7
            row = (points, base, long, float(times[f.stem]), passes, wins, budget, hits, moved,
                   changed, distant, far, displaced)
            groups["all"].append(row)
            groups[f.stem.rsplit("_n", 1)[0].removeprefix("plain_")].append(row)
        print(w, "family cases points vs_short% vs_long% wins_short wins_long mean_s max_s",
              "passes wins budget hits moved changed distant far displaced")
        for group, rows in groups.items():
            points, base, long, times, *metrics = zip(*rows)
            print(group, len(rows), round(sum(points), 6),
                  *(round(100 * (sum(points) / sum(ref) - 1), 5) for ref in (base, long)),
                  *(sum(p > q for p, q in zip(points, ref)) for ref in (base, long)),
                  round(statistics.mean(times), 3), round(max(times), 3),
                  *(round(statistics.mean(r), 3) for r in metrics))


if __name__ == "__main__":
    files = cases()
    baseline(files, out)
    if screen(files):
        checks(files)
        run(files)
        report(files)
