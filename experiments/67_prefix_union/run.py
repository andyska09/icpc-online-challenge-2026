import math
import statistics
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, "experiments/66_assignment")
from run import cases, evaluate, score

src = Path("scratch/66_assignment")
out = Path("scratch/67_prefix_union")


def small():
    count = 0
    for file in sorted(Path("instances/small").glob("*.in"))[::7]:
        fields = file.with_suffix(".brute").read_text().splitlines()
        n = int(fields[0].split()[1])
        orders = [" ".join(line.split()[1:]) for line in fields if line.startswith("best_order: ")]
        orders += [" ".join(line.split()[4:]) for line in fields if line.startswith("sample: 1 ")]
        if not 2 <= n <= 8 or len(orders) < 2:
            continue
        (out / "small.base").write_text(orders[1])
        (out / "small.long").write_text(orders[0])
        (out / "small.pool").write_text("\n".join((orders * 25)[:25]))
        with file.open() as f:
            subprocess.run([out / "san", out / "small", out / "test"], stdin=f, check=True)
        count += 1
    assert count
    print("Exhaustive comparisons", count, flush=True)


def measure(file):
    with file.open() as f:
        subprocess.run([out / "main", src / file.stem, out / file.stem], stdin=f, check=True)
    def parent(stage):
        return score(file, src / f"{file.stem}.{stage}", stage == "raw")
    row = {"base": parent("base"), "long": parent("long")}
    for line in (out / f"{file.stem}.stats").read_text().splitlines():
        kind, delta = line.split()
        points = score(file, out / f"{file.stem}.{kind}")
        anchor = max(row["base"], row["long"] if kind == "long" else parent(kind))
        bound = anchor * math.exp(float(delta))
        assert anchor - 1e-8 <= points <= bound + 1e-8
        row[kind + "_mix"] = points, anchor, bound
    return row


def report(rows):
    for kind in ["raw_mix", "priced_mix", "long_mix"]:
        values = [r[kind] for r in rows]
        points, parents, bounds = [sum(column) for column in zip(*values)]
        print(kind, "points", points, "best parents", parents, "ceiling", bounds)
        for key in ["base", "long", "parent"]:
            refs = [r[key] if key != "parent" else r[kind][1] for r in rows]
            changes = [100 * (r[kind][0] / ref - 1) for r, ref in zip(rows, refs)]
            se = statistics.stdev(changes) / math.sqrt(len(rows))
            print("vs", key, "wins", sum(x > 1e-8 for x in changes), "total %", 100 * (points / sum(refs) - 1),
                  "upper %", 100 * (bounds / sum(refs) - 1), "mean %", statistics.mean(changes), "se", se)


with evaluate.lock():
    out.mkdir(parents=True, exist_ok=True)
    for name, flags in [("main", evaluate.RELEASE), ("san", evaluate.SANITIZED)]:
        ok, warnings = evaluate.build(Path(__file__).with_name("main.cpp"), out / name, flags)
        if not ok or any("warning:" in line for line in warnings):
            sys.exit("\n".join(warnings))
    small()
    files = cases()
    with ThreadPoolExecutor(8) as pool:
        rows = list(pool.map(measure, files))
    report(rows)
    print("pin10")
    report([r for r, file in zip(rows, files) if "pin10" in file.name])
