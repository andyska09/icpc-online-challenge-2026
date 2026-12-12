"""Write copies of one instance in which the position intervals grow around the hidden order.

uv run experiments/42_width_sweep/widen.py SOURCE.in SEED OUT_DIR WIDTH...

SOURCE.hidden holds the hidden order. WIDTH is an integer W or full.
Agent i at position p of the hidden order gets [max(1, p - floor(a_i W)), min(N, p + floor(b_i W))],
with a_i and b_i drawn once from SEED, so the intervals of a larger W contain those of a smaller W.
full gives [1, N] to every agent. All other tokens and all whitespace stay as they are.
The copy of W gets the name of SOURCE with its interval kind replaced by wW, and the script prints its manifest row.
"""
import math
import random
import re
import sys
from pathlib import Path


def intervals(pos, a, b, n, width):
    if width == "full":
        return [(1, n)] * n
    w = int(width)
    return [(max(1, p - math.floor(x * w)), min(n, p + math.floor(y * w))) for p, x, y in zip(pos, a, b)]


def main():
    if len(sys.argv) < 5:
        sys.exit(__doc__)
    source, seed, out_dir, widths = Path(sys.argv[1]), int(sys.argv[2]), Path(sys.argv[3]), sys.argv[4:]
    parts = re.split(r"(\s+)", source.read_text())
    words = [k for k, part in enumerate(parts) if part and not part.isspace()]
    n = int(parts[words[0]])
    hidden = [int(x) - 1 for x in source.with_suffix(".hidden").read_text().split()]
    pos = [0] * n
    for k, agent in enumerate(hidden):
        pos[agent] = k + 1
    m = int(parts[words[3 + 4 * n + 2 * n * n]])
    first = 4 + 4 * n + 2 * n * n + 2 * m
    assert first + 2 * n == len(words) and sorted(hidden) == list(range(n))
    rng = random.Random(seed)
    a = [rng.random() for _ in range(n)]
    b = [rng.random() for _ in range(n)]
    family, variant, _, _ = source.stem.split("_")
    shape, prec, _, budget = variant.split("-")
    for width in widths:
        for i, (lo, hi) in enumerate(intervals(pos, a, b, n, width)):
            assert lo <= pos[i] <= hi
            parts[words[first + 2 * i]], parts[words[first + 2 * i + 1]] = str(lo), str(hi)
        kind = f"{shape}-{prec}-w{width}-{budget}"
        name = source.name.replace(variant, kind)
        (out_dir / name).write_text("".join(parts))
        print("\t".join([name, family, kind, str(n), str(m), budget, str(seed)]))


main()
