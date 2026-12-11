"""Write one quick instance for a first look at a search: no constraints, uniform values.

uv run tools/gen_quick.py N SEED gain|loose|mixed OUT_FILE

gain: only the gain counts. loose: the budget is 10^15. mixed: the budget is the cost of a random order.
tools/look.py reads gain_500.in, loose_500.in and mixed_500.in in scratch/instances/quick/.
"""
import random
import sys


def main():
    if len(sys.argv) < 5:
        sys.exit(__doc__)
    n, seed, kind, path = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3], sys.argv[4]
    rng = random.Random(seed)
    gain_only = kind == "gain"
    out = [f"{n} 1000 1000000000000000"]
    for _ in range(n):
        o = 0 if gain_only else rng.randint(0, 50000)
        out.append(f"{rng.randint(0, 100000) / 1000:.3f} {o} {rng.randint(1, 10000)} {rng.randint(1, 10000)}")
    for i in range(n):
        out.append(" ".join("0" if i == j else f"{rng.randint(0, 100000) / 1000:.3f}" for j in range(n)))
    for i in range(n):
        out.append(" ".join("0" if gain_only or i == j else f"{rng.randint(0, 1000) / 1000:.3f}" for j in range(n)))
    out.append("0")
    out.extend(f"1 {n}" for _ in range(n))
    if kind == "mixed":
        order = list(range(n))
        rng.shuffle(order)
        cost, context = 0, 1000
        rows = [line.split() for line in out[1 : n + 1]]
        for a in order:
            cost += int(rows[a][2]) * context + int(rows[a][3]) * int(rows[a][1])
            context += int(rows[a][1])
        out[0] = f"{n} 1000 {cost}"
    with open(path, "w") as f:
        f.write("\n".join(out) + "\n")


main()
