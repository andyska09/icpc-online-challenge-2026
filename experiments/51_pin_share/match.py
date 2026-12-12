"""Match the judge's tests 10, 17, 23, 3, 5 and 18 to the cells of the grid, with the fingerprint of 48_judge_mirror.

uv run experiments/51_pin_share/match.py pick RUNS_DIR
uv run experiments/51_pin_share/match.py table RUNS_DIR
uv run experiments/51_pin_share/match.py mirror RUNS_DIR

RUNS_DIR holds SOLVER_SET.tsv of tools/evaluate.py for old, s10, s30, s44, s44b (s44 again), best and bestlong (30 s).
The seed of an instance names its set: grid from 51000, confirm from 51400, mirror2 from 51500.
pick prints FAMILY VARIANT N of the 3 best grid cells of tests 10, 17 and 23, and of the old best match.
table gives d2 on the grid and on the confirm set, and the room of the best solver at 30 s on the confirm cells.
mirror gives the 25-test totals of each solver on mirror2 (4 instances for each test) against the judge.
"""
import math
import statistics as st
import sys
from collections import defaultdict
from pathlib import Path

SOURCE = Path(__file__).resolve().parents[1] / "48_judge_mirror/match.py"
M48 = {"__file__": str(SOURCE), "__name__": "match48"}
exec(SOURCE.read_text().removesuffix("main()\n"), M48)

TESTS = [10, 17, 23, 3, 5, 18]
PICKED = [10, 17, 23]
TOP = 3
OLD_MATCH = ("plain", "block-chains-pinned-mid", 400)
CONFIRM_SEED = 51400
MIRROR_SEED = 51500
SOLVERS = ["old", "s10", "s30", "s44"]


def sets(runs_dir):
    rows = M48["instances"](runs_dir, False)
    return ([x for x in rows if x["seed"] < CONFIRM_SEED],
            [x for x in rows if CONFIRM_SEED <= x["seed"] < MIRROR_SEED],
            [x for x in rows if x["seed"] >= MIRROR_SEED])


def ranked(test, table):
    return M48["ranked"](test, table, "small")


def fingerprint(row):
    return f"{row['points']:.2f} | " + " / ".join(f"{row[k]:+.2f}" for k in M48["CHANGES"])


def room(rows):
    gains = [100 * (x["raw"]["bestlong"] - x["raw"]["best"]) / x["raw"]["best"] for x in rows]
    return f"{st.mean(gains):+.2f} ± {st.stdev(gains) / math.sqrt(len(gains)):.2f}"


def pick(runs_dir):
    grid = M48["cells"](sets(runs_dir)[0])
    tests = M48["judge"]()
    chosen = [cell for t in PICKED for _, cell in ranked(tests[t], grid)[:TOP]]
    for cell in dict.fromkeys([*chosen, OLD_MATCH]):
        print(*cell)


def table(runs_dir):
    grid_rows, confirm_rows, _ = sets(runs_dir)
    grid, confirm = M48["cells"](grid_rows), M48["cells"](confirm_rows) if confirm_rows else {}
    by_cell = defaultdict(list)
    for x in confirm_rows:
        by_cell[x["cell"]].append(x)
    tests = M48["judge"]()
    print("| test | judge points | judge old / 10 / 30 to 44 in % | rank | cell | d2 grid | grid points "
          "| grid old / 10 / 30 to 44 in % | d2 confirm | confirm points | confirm old / 10 / 30 to 44 in % "
          "| best 30 s over 4.3 s in % |")
    print("|--:|--:|:--|--:|:--|--:|--:|:--|--:|--:|:--|--:|")
    for t in TESTS:
        test = tests[t]
        order = ranked(test, grid)
        ranks = {cell: k + 1 for k, (_, cell) in enumerate(order)}
        head = f"| {t} | {test['points']:.2f} | " + " / ".join(f"{test[k]:+.2f}" for k in M48["CHANGES"])
        for d, cell in [*order[:TOP], *[(d, c) for d, c in order[TOP:] if c == OLD_MATCH]]:
            cols = ["", "", "", ""]
            if cell in confirm:
                cols = [f"{M48['distance'](test, confirm[cell]):.1f}", fingerprint(confirm[cell]), room(by_cell[cell])]
            print(f"{head} | {ranks[cell]} | {M48['name'](cell)} | {d:.1f} | {fingerprint(grid[cell])} | "
                  + " | ".join(cols) + " |")
        print(f"test {t}: {sum(d <= M48['CLOSE'] for d, _ in order)} of {len(order)} grid cells with d2 <= {M48['CLOSE']}",
              file=sys.stderr)


def mirror(runs_dir):
    by_test = defaultdict(list)
    for x in sets(runs_dir)[2]:
        by_test[(x["seed"] - MIRROR_SEED) // 4 + 1].append(x)
    tests = M48["judge"]()
    totals = defaultdict(float)
    for t, rows in by_test.items():
        for k in SOLVERS:
            totals[("judge", k)] += tests[t]["raw"][k]
            totals[("mirror2", k)] += st.mean((x["raw"]["s44"] + x["raw"]["s44b"]) / 2 if k == "s44" else x["raw"][k]
                                              for x in rows)
    print(f"{len(by_test)} tests")
    for k in SOLVERS:
        print(f"  {k}: judge {totals[('judge', k)]:.3f}, mirror2 {totals[('mirror2', k)]:.3f}, "
              f"to s44: judge {totals[('judge', 's44')] - totals[('judge', k)]:+.3f}, "
              f"mirror2 {totals[('mirror2', 's44')] - totals[('mirror2', k)]:+.3f}")
    rows = [x for xs in by_test.values() for x in xs]
    for a, b in [("s44", "s44b"), ("old", "s44"), ("s10", "s44"), ("s30", "s44")]:
        diffs = [x["raw"][b] - x["raw"][a] for x in rows]
        print(f"{b} against {a} on mirror2: {st.mean(diffs):+.4f} ± {st.stdev(diffs) / math.sqrt(len(diffs)):.4f} "
              f"points for each instance, {len(diffs)} instances")


if len(sys.argv) != 3 or sys.argv[1] not in ("pick", "table", "mirror"):
    sys.exit(__doc__)
{"pick": pick, "table": table, "mirror": mirror}[sys.argv[1]](Path(sys.argv[2]))
