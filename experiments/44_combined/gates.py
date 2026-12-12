"""Print for each instance of the given sets which part of the combined solver acts on it: stages, lists or none.

uv run experiments/44_combined/gates.py SET_DIR...
"""
import sys
from pathlib import Path


def gate(path):
    tokens = path.read_text().split()
    n = int(tokens[0])
    at = 3 + 4 * n + 2 * n * n
    m = int(tokens[at])
    at += 1 + 2 * m
    widths = [int(tokens[at + 2 * a + 1]) - int(tokens[at + 2 * a]) for a in range(n)]
    part = [w for w in widths if w < n - 1]
    if m == 0 and part and max(part) == 0 and 4 * len(part) <= n:
        return "stages"
    if m > 0 and not part:
        return "lists"
    return "none"


def main():
    if not sys.argv[1:] or sys.argv[1] == "--help":
        sys.exit(__doc__)
    for folder in sys.argv[1:]:
        for path in sorted(Path(folder).glob("*.in")):
            print(f"{path.name}\t{gate(path)}")


main()
