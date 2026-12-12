"""The points of the best solver and of the exact program for each width of the intervals, and the drops of the points.

uv run experiments/42_width_sweep/table.py SET_DIR RUN_DIR

RUN_DIR holds short.tsv and short_again.tsv (4.3 s), long.tsv (30 s), exact.tsv, and the orders of the two short runs.
A proven loss at a width is the best points found at a smaller width, by any run or the exact program, minus the mean
points of the two 4.3 s runs at this width, in % of that best. A drop is clear if it is larger than 3 standard errors of
the noise of two 4.3 s runs at both widths and, at 4.3 s, both runs at the larger width are below both at the smaller.
"""
import csv
import math
import statistics
import sys
from pathlib import Path

RUNS = ("short", "short_again", "long")


def read(path):
    with open(path) as f:
        return {row["file"]: row for row in csv.DictReader(f, delimiter="\t")}


def width_of(variant):
    w = variant.split("-")[2][1:]
    return math.inf if w == "full" else int(w)


def label(w):
    return "full" if w == math.inf else str(w)


def walls(instance, output):
    words = Path(instance).read_text().split()
    n = int(words[0])
    first = 4 + 4 * n + 2 * n * n + 2 * int(words[3 + 4 * n + 2 * n * n])
    lo, hi = words[first::2], words[first + 1::2]
    order = [int(x) - 1 for x in Path(output).read_text().split()]
    return sum(int(lo[a]) == k + 1 or int(hi[a]) == k + 1 for k, a in enumerate(order))


def load(set_dir, run_dir):
    manifest = read(set_dir / "manifest.tsv")
    runs = {name: read(run_dir / f"{name}.tsv") for name in RUNS}
    exact = read(run_dir / "exact.tsv")
    cells = {}
    for file, row in manifest.items():
        r1, r2, long = (float(runs[name][file]["points"]) for name in RUNS)
        ex = exact.get(file, {})
        scored = ex.get("points", "") not in ("", "invalid")
        cells[(int(row["N"]), row["seed"]), width_of(row["variant"])] = {
            "file": file,
            "runs": (r1, r2),
            "short": (r1 + r2) / 2,
            "long": long,
            "cb": statistics.mean(float(runs[name][file]["cost_over_budget"]) for name in RUNS[:2]),
            "exact": float(ex["points"]) if scored else None,
            "proven": ex.get("proven") == "yes",
            "walls": statistics.mean(walls(set_dir / file, run_dir / name / (Path(file).stem + ".out")) for name in RUNS[:2]),
        }
    return runs, exact, cells


def add_losses(cells, sources, widths):
    for s in sources:
        best = 0.0
        for w in widths:
            c = cells[s, w]
            c["loss"] = max(0.0, 100 * (best - c["short"]) / best) if best > 0 else 0.0
            best = max(best, *c["runs"], c["long"], c["exact"] or 0.0)


def noise(cells, sources, widths):
    return {w: 100 * math.sqrt(statistics.mean(((a - b) / ((a + b) / 2)) ** 2 / 2 for a, b in
                                               (cells[s, w]["runs"] for s in sources))) for w in widths}


def table(cells, group, widths):
    print("| width | points at 4.3 s | points at 30 s | gain of 30 s in % | Cost / B at 4.3 s | best points proven by the exact program "
          "| loss against the proven best at 4.3 s / 30 s in % | largest proven loss in % |")
    print("|:--|--:|--:|--:|--:|--:|--:|--:|")
    mean = statistics.mean
    for w in widths:
        cs = [cells[s, w] for s in group]
        proven = len(cs) == sum(c["proven"] for c in cs)
        count = sum(c["proven"] for c in cs)
        exact = f"{mean(c['exact'] for c in cs):.3f}" if proven else f"{count} of {len(cs)} proven" if count else ""
        gap = " / ".join(f"{mean(100 * (c['exact'] - c[key]) / c['exact'] for c in cs):.2f}" for key in ("short", "long")
                         ) if proven else ""
        print(f"| {label(w)} | {mean(c['short'] for c in cs):.3f} | {mean(c['long'] for c in cs):.3f} | "
              f"{mean(100 * (c['long'] - c['short']) / c['short'] for c in cs):+.2f} | {mean(c['cb'] for c in cs):.4f} | "
              f"{exact} | {gap} | {mean(c['loss'] for c in cs):.2f} |")


def drops(cells, sources, widths, sigma):
    for s in sources:
        for time in ("4.3 s", "30 s"):
            key = "short" if time == "4.3 s" else "long"
            for i, w1 in enumerate(widths):
                for w2 in widths[i + 1:]:
                    a, b = cells[s, w1][key], cells[s, w2][key]
                    if b >= a:
                        continue
                    drop = 100 * (a - b) / a
                    sd = math.sqrt((sigma[w1] ** 2 + sigma[w2] ** 2) / (2 if key == "short" else 1))
                    apart = key == "long" or max(cells[s, w2]["runs"]) < min(cells[s, w1]["runs"])
                    clear = apart and drop > 3 * sd
                    size = f"{drop / sd:.1f} sd" if sd > 0 else "no noise"
                    print(f"N = {s[0]}, seed {s[1]}, {time}: width {label(w1)} to {label(w2)}: "
                          f"-{drop:.3f} % ({size}), {'clear' if clear else 'in the noise'}")


def checks(runs, exact, cells, sources, widths):
    for name, run in runs.items():
        bad = [file for file, row in run.items() if row["valid"] != "yes"]
        print(f"{name}: invalid orders {len(bad)} {bad}, longest run {max(float(r['seconds']) for r in run.values()):.3f} s")
    for s in sources:
        c = cells[s, 0]
        same = all(abs(p - c["exact"]) < 1e-9 for p in (*c["runs"], c["long"]))
        values = [cells[s, w]["exact"] for w in widths if cells[s, w]["exact"] is not None]
        rising = all(x <= y + 1e-9 for x, y in zip(values, values[1:]))
        print(f"N = {s[0]}, seed {s[1]}: width 0 gives the hidden order in every run: {same}, "
              f"exact points never fall with the width: {rising}")
    for row in exact.values():
        print("exact", "\t".join(row.values()))


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    runs, exact, cells = load(Path(sys.argv[1]), Path(sys.argv[2]))
    sources = sorted({s for s, _ in cells})
    widths = sorted({w for _, w in cells})
    add_losses(cells, sources, widths)
    sigma = noise(cells, sources, widths)
    table(cells, sources, widths)
    for n in sorted({s[0] for s in sources}):
        print(f"\nN = {n}")
        table(cells, [s for s in sources if s[0] == n], widths)
    for s in sources:
        print(f"\nN = {s[0]}, seed {s[1]}")
        table(cells, [s], widths)
    print("\n| width | noise of one 4.3 s run in % | agents at an end of their interval | share of N in % |")
    print("|:--|--:|--:|--:|")
    for w in widths:
        count = statistics.mean(cells[s, w]["walls"] for s in sources)
        share = statistics.mean(100 * cells[s, w]["walls"] / s[0] for s in sources)
        print(f"| {label(w)} | {sigma[w]:.3f} | {count:.1f} | {share:.1f} |")
    for n in sorted({s[0] for s in sources}):
        group = [s for s in sources if s[0] == n]
        print(f"N = {n}: agents at an end: " + ", ".join(
            f"{label(w)}: {statistics.mean(cells[s, w]['walls'] for s in group):.1f}" for w in widths))
    print()
    drops(cells, sources, widths, sigma)
    print()
    checks(runs, exact, cells, sources, widths)


main()
