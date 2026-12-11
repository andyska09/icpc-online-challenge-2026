"""For each kind of instance: how wide the valid range of a run move is, what ends it, and how many moves the budget stops.

uv run experiments/24_blocked_moves/table.py COUNTS_TXT
"""
import sys
from collections import defaultdict


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    kinds = defaultdict(list)
    with open(sys.argv[1]) as f:
        for line in f:
            name, *numbers = line.split()
            runs, width, *rest = (float(x) for x in numbers)
            ends = [rest[k] + rest[k + 4] for k in range(4)]
            total = sum(ends)
            kinds[name.split("_")[1]].append([100 * width] + [100 * e / total for e in ends] + [100 * rest[9] / rest[8]])
    print("| kind | valid range in % of all places | ends at the end of the order in % | at an agent that cannot shift in % | at the run's own interval in % | at precedence in % | moves over the budget in % |")
    print("|:--|--:|--:|--:|--:|--:|--:|")
    for kind, rows in sorted(kinds.items()):
        print(f"| {kind} | " + " | ".join(f"{sum(row[k] for row in rows) / len(rows):.1f}" for k in range(6)) + " |")


main()
