"""For each kind of instance and each kind of move: how many drawn moves get a value, pass the annealing test, and are valid and applied.

uv run experiments/34_wasted_moves/table.py COUNTS_TXT
"""
import sys
from collections import defaultdict

MOVES = ["list", "swap", "run"]


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    kinds = defaultdict(list)
    with open(sys.argv[1]) as f:
        for line in f:
            name, *numbers = line.split()
            kinds[name.split("_")[1]].append([float(x) for x in numbers])
    columns = [f"{move}: {what}" for move in MOVES for what in ("drawn in millions", "with a value in %", "applied in % of drawn", "invalid in % of those that pass the test")]
    print("| kind | " + " | ".join(columns) + " |")
    print("|:--|" + "--:|" * len(columns))
    for kind, rows in sorted(kinds.items()):
        parts = []
        for t in range(3):
            drawn, evaluated, passed, applied = (sum(row[4 * t + k] for row in rows) / len(rows) for k in range(4))
            parts += [f"{drawn / 1e6:.1f}", f"{100 * evaluated / max(drawn, 1):.0f}", f"{100 * applied / max(drawn, 1):.1f}", f"{100 * (passed - applied) / max(passed, 1):.0f}"]
        print(f"| {kind} | " + " | ".join(parts) + " |")


main()
