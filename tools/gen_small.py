"""Write the 1000 small instances (at most 9 agents) for the exhaustive search: uv run tools/gen_small.py OUT_DIR.

Instance i uses seed i. Its slot i % 10 picks the family:
0-3 free (no precedence, all intervals [1,N], a budget above the largest cost),
4-7 tight (precedence, intervals and a budget around a hidden valid order),
8-9 one degenerate twist, on a free base (8) or a tight base (9).
"""
import random
import sys
from pathlib import Path

TWISTS = ["o_zero", "ties", "n1", "n2", "q_zero", "s_zero", "r_zero", "qs_zero"]


def real(thousandths):
    return f"{thousandths // 1000}.{thousandths % 1000:03d}"


def cost(order, l0, o, pin, pout):
    total, context = 0, l0
    for a in order:
        total += pin[a] * context + pout[a] * o[a]
        context += o[a]
    return total


def make(index):
    rng = random.Random(index)
    slot = index % 10
    twist = TWISTS[(index // 10) % len(TWISTS)] if slot >= 8 else None
    tight = 4 <= slot <= 7 or slot == 9
    n = {"n1": 1, "n2": 2}.get(twist, rng.randint(2, 9))

    l0 = rng.choice([rng.randint(1, 100), rng.randint(1, 200000)])
    o_top, p_top = rng.choice([(100, 10), (50000, 10000), (50000, 10), (100, 10000)])
    o = [rng.randint(0, o_top) for _ in range(n)]
    pin = [rng.randint(1, p_top) for _ in range(n)]
    pout = [rng.randint(1, p_top) for _ in range(n)]
    q = [rng.randint(0, 100000) for _ in range(n)]
    s = [[0 if i == j else rng.randint(0, 100000) for j in range(n)] for i in range(n)]
    r = [[0 if i == j else rng.randint(0, 1000) for j in range(n)] for i in range(n)]

    if twist == "o_zero":
        zero = range(n) if rng.random() < 0.5 else rng.sample(range(n), rng.randint(1, n))
        for i in zero:
            o[i] = 0
    if twist == "ties":
        ratios = [(rng.randint(1, 50), rng.randint(1, 10)) for _ in range(2)]
        for i in range(n):
            c, d = rng.choice(ratios)
            k = rng.randint(1, min(50000 // c, 10000 // d))
            o[i], pin[i] = k * c, k * d
    if twist in ("q_zero", "qs_zero") or (twist == "n1" and rng.random() < 0.5):
        q = [0] * n
    if twist in ("s_zero", "qs_zero"):
        s = [[0] * n for _ in range(n)]
    if twist == "r_zero":
        r = [[0] * n for _ in range(n)]

    if tight:
        hidden = list(range(n))
        rng.shuffle(hidden)
        density = rng.choice([0, 0.1, 0.3, 0.6])
        pairs = [(hidden[i], hidden[j]) for i in range(n) for j in range(i + 1, n)]
        edges = [pair for pair in pairs if rng.random() < density]
        rng.shuffle(edges)
        width = rng.randint(0, n)
        intervals = [None] * n
        for k, a in enumerate(hidden, start=1):
            intervals[a] = (max(1, k - rng.randint(0, width)), min(n, k + rng.randint(0, width)))
        hidden_cost = cost(hidden, l0, o, pin, pout)
        budget = hidden_cost + rng.choice([0, rng.randint(0, hidden_cost // 10)])
    else:
        edges = []
        intervals = [(1, n)] * n
        largest = sum(l0 * pin[i] + pout[i] * o[i] for i in range(n))
        pairs = [(a, b) for a in range(n) for b in range(a + 1, n)]
        largest += sum(max(o[a] * pin[b], o[b] * pin[a]) for a, b in pairs)
        budget = largest * rng.choice([1, 2, 5])

    lines = [f"{n} {l0} {budget}"]
    lines += [f"{real(q[i])} {o[i]} {pin[i]} {pout[i]}" for i in range(n)]
    lines += [" ".join(real(x) for x in line) for line in s]
    lines += [" ".join(real(x) for x in line) for line in r]
    lines.append(str(len(edges)))
    lines += [f"{a + 1} {b + 1}" for a, b in edges]
    lines += [f"{left} {right}" for left, right in intervals]
    name = f"{index:04d}_{'tight' if tight else 'free'}" + (f"_{twist}" if twist else "")
    return name, "\n".join(lines) + "\n"


def main():
    if sys.argv[1:2] in ([], ["--help"]):
        sys.exit(__doc__)
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    for index in range(1000):
        name, text = make(index)
        (out / f"{name}.in").write_text(text)


if __name__ == "__main__":
    main()
