"""Write a copy of one instance in which one part of the points no longer depends on the order.

uv run experiments/37_stuck_term/strip.py MODE SOURCE COPY

MODE arcs: every output length O_i becomes 0, so the Cost is the same for every order.
MODE cost: every entry of S and R becomes 0, so the gain and the risk are the same for every order.
All other tokens and all whitespace stay as they are. A zero real takes the format of S_1,1 and R_1,1 of the source.
"""
import re
import sys
from pathlib import Path


def strip(text, mode):
    parts = re.split(r"(\s+)", text)
    words = [k for k, part in enumerate(parts) if part and not part.isspace()]
    n = int(parts[words[0]])
    if mode == "arcs":
        for i in range(n):
            parts[words[4 + 4 * i]] = "0"
    else:
        for start in (3 + 4 * n, 3 + 4 * n + n * n):
            zero = parts[words[start]]
            for w in range(start, start + n * n):
                parts[words[w]] = zero
    return "".join(parts)


def main():
    if len(sys.argv) != 4 or sys.argv[1] not in ("arcs", "cost"):
        sys.exit(__doc__)
    mode, source, copy = sys.argv[1:]
    Path(copy).write_text(strip(Path(source).read_text(), mode))


main()
