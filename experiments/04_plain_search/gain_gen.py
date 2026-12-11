import random
import sys
from pathlib import Path


def write(path, n, rng, edges, intervals):
    lines = [f"{n} 1000 1000000000000000"]
    lines += [f"{rng.randint(0, 100000) / 1000:.3f} 0 {rng.randint(1, 10000)} {rng.randint(1, 10000)}" for _ in range(n)]
    for i in range(n):
        lines.append(" ".join("0" if i == j else f"{rng.randint(0, 100000) / 1000:.3f}" for j in range(n)))
    lines += [" ".join(["0"] * n)] * n
    lines.append(str(len(edges)))
    lines += [f"{u + 1} {v + 1}" for u, v in edges]
    lines += [f"{lo + 1} {hi + 1}" for lo, hi in intervals]
    path.write_text("\n".join(lines) + "\n")


def main():
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    for n in (10, 20, 50, 100, 200, 500):
        for seed in range(1, 6):
            write(out / f"free_n{n}_s{seed}.in", n, random.Random(n * 100 + seed), [], [(0, n - 1)] * n)
    for n in (10, 20, 30, 40):
        for seed in range(1, 4):
            rng = random.Random(n * 1000 + seed)
            hidden = list(range(n))
            rng.shuffle(hidden)
            edges = set()
            while len(edges) < n:
                a = rng.randrange(n - 1)
                b = min(n - 1, a + rng.randint(1, 6))
                edges.add((hidden[a], hidden[b]))
            intervals = [None] * n
            for k, agent in enumerate(hidden):
                width = rng.choice([0, 2, 5, n])
                intervals[agent] = (max(0, k - width), min(n - 1, k + width))
            write(out / f"tied_n{n}_s{seed}.in", n, rng, sorted(edges), intervals)


main()
