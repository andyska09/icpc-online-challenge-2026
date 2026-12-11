import random
import sys


def matrix(rng, n, top, symmetric):
    m = [[0] * n for _ in range(n)]
    for i in range(n):
        for j in range(n):
            if i != j and not (symmetric and j < i):
                m[i][j] = rng.randint(0, top)
                if symmetric:
                    m[j][i] = m[i][j]
    return m


def main():
    n, seed, kind, path = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3], sys.argv[4]
    rng = random.Random(seed)
    out = [f"{n} 1000 1000000000000000"]
    out += [f"{rng.randint(0, 100000) / 1000:.3f} 0 {rng.randint(1, 10000)} {rng.randint(1, 10000)}" for _ in range(n)]
    for top in (100000, 1000):
        out += [" ".join(f"{v / 1000:.3f}" for v in row) for row in matrix(rng, n, top, kind == "sym")]
    out.append("0")
    out += [f"1 {n}"] * n
    with open(path, "w") as f:
        f.write("\n".join(out) + "\n")


main()
