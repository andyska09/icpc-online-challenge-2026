import csv
import sys
from collections import defaultdict
from pathlib import Path

LIMITS = ("0.5", "1", "2", "4")


def mean(values):
    return sum(values) / len(values)


def main():
    runs_dir, bound_dir, speed_tsv = map(Path, sys.argv[1:])
    rows = {}
    for t in LIMITS:
        with open(runs_dir / f"dev_{t}.tsv") as f:
            for row in csv.DictReader(f, delimiter="\t"):
                rows.setdefault(row["file"], {"family": row["family"], "n": int(row["n"])})[t] = row
    failed = False
    for name, r in rows.items():
        r["variant"] = name.split("_")[1]
        text = (bound_dir / name.replace(".in", ".bound")).read_text()
        r["bound"] = next(float(line.split()[1]) for line in text.splitlines() if line.startswith("points_bound:"))
        r["points"] = {t: float(r[t]["points"]) for t in LIMITS}
        for t in LIMITS:
            if r[t]["valid"] != "yes" or float(r[t]["seconds"]) >= 4.5 or r["points"][t] > r["bound"] * (1 + 1e-9):
                failed = True
                print(f"fail\t{name}\t{t} s\tvalid {r[t]['valid']}\t{r[t]['seconds']} s\t{r['points'][t]} > {r['bound']}?")

    groups = defaultdict(list)
    for r in rows.values():
        groups[r["family"]].append(r)
        groups["all"].append(r)
    print("| family | mean bound | 0.5 s | 1 s | 2 s | 4 s | gap to the bound at 4 s |")
    print("|:--|--:|--:|--:|--:|--:|--:|")
    for family in ("gain", "cost", "risk", "mixed", "all"):
        g = groups[family]
        points = " | ".join(f"{mean([r['points'][t] for r in g]):.2f}" for t in LIMITS)
        gap = mean([r["bound"] - r["points"]["4"] for r in g])
        ratio = mean([r["bound"] / r["points"]["4"] for r in g])
        print(f"| {family} | {mean([r['bound'] for r in g]):.2f} | {points} | {gap:.2f} ({ratio:.3f}x) |")

    def table(title, key):
        print(f"\n{title}\tcount\tbound\t0.5 s\t4 s\t4 s - 0.5 s\tbound - 4 s\tbound/4 s")
        sets = defaultdict(list)
        for r in rows.values():
            sets[key(r)].append(r)
        for k, g in sorted(sets.items()):
            print(f"{k}\t{len(g)}\t{mean([r['bound'] for r in g]):.2f}\t{mean([r['points']['0.5'] for r in g]):.2f}"
                  f"\t{mean([r['points']['4'] for r in g]):.2f}\t{mean([r['points']['4'] - r['points']['0.5'] for r in g]):+.3f}"
                  f"\t{mean([r['bound'] - r['points']['4'] for r in g]):.2f}\t{mean([r['bound'] / r['points']['4'] for r in g]):.3f}")
        return sets

    table("N", lambda r: f"{r['n']:03d}")
    for part, label in enumerate(("shape", "precedence", "intervals", "budget")):
        table(label, lambda r, part=part: f"{r['family']}/{r['variant'].split('-')[part]}")
    sets = table("variant", lambda r: f"{r['family']}_{r['variant']}")

    def top(title, score):
        print(f"\n{title}")
        for k, g in sorted(sets.items(), key=lambda item: -score(item[1]))[:10]:
            print(f"  {k}\t{score(g):.3f}")

    top("10 variants with the most gain from 0.5 s to 4 s (points)", lambda g: mean([r["points"]["4"] - r["points"]["0.5"] for r in g]))
    top("10 variants with the largest gap to the bound at 4 s (points)", lambda g: mean([r["bound"] - r["points"]["4"] for r in g]))
    top("10 variants with the largest bound/points at 4 s", lambda g: mean([r["bound"] / r["points"]["4"] for r in g]))

    rates = defaultdict(list)
    with open(speed_tsv) as f:
        for line in f:
            _, n, _, rate = line.split("\t")
            rates[int(n)].append(float(rate))
    print("\nN\ttried moves per second of anneal (mean, min, max)")
    for n, values in sorted(rates.items()):
        print(f"{n}\t{mean(values) / 1e6:.1f}M\t{min(values) / 1e6:.1f}M\t{max(values) / 1e6:.1f}M")
    print("\nlongest run", max(float(r[t]["seconds"]) for r in rows.values() for t in LIMITS), "s")
    print("FAIL" if failed else "PASS")


main()
