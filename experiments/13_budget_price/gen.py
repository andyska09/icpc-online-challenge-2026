import random
import sys
from functools import cmp_to_key


def main():
    n, seed, factor, path = int(sys.argv[1]), int(sys.argv[2]), float(sys.argv[3]), sys.argv[4]
    rng = random.Random(seed)
    l0 = 1000
    agents = [(rng.randint(0, 100000), rng.randint(0, 50000), rng.randint(1, 10000), rng.randint(1, 10000)) for _ in range(n)]
    order = sorted(range(n), key=cmp_to_key(lambda a, b: agents[a][1] * agents[b][2] - agents[b][1] * agents[a][2]))
    least, tokens = 0, l0
    for a in order:
        least += agents[a][2] * tokens + agents[a][3] * agents[a][1]
        tokens += agents[a][1]
    out = [f"{n} {l0} {int(least * factor) + 1}"]
    out += [f"{q / 1000:.3f} {o} {pin} {pout}" for q, o, pin, pout in agents]
    for top in (100000, 1000):
        out += [" ".join("0" if i == j else f"{rng.randint(0, top) / 1000:.3f}" for j in range(n)) for i in range(n)]
    out.append("0")
    out += [f"1 {n}"] * n
    with open(path, "w") as f:
        f.write("\n".join(out) + "\n")


main()
