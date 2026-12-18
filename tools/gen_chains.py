import random


def generate(out, seed, share, linear=False):
    rng = random.Random(seed)
    n = 400
    order = rng.sample(range(n), n)
    length = [rng.randint(0, 50000) for _ in order]

    def draw():
        u = rng.random()
        return round(1 + 9999 * u if linear else 10**(4 * u))

    price = [draw() for _ in order]
    output = [draw() for _ in order]
    last = {}
    edges = []
    windows = [(1, n)] * n
    tokens = start = round(200000**rng.random())
    budget = 0
    for i, a in enumerate(order, 1):
        chain = rng.randrange(20)
        if chain in last:
            edges.append((last[chain] + 1, a + 1))
        last[chain] = a
        if i in (1, n) or rng.random() < share:
            windows[a] = (i, i)
        budget += tokens * price[a] + length[a] * output[a]
        tokens += length[a]
    file = out / f"{seed}.in"
    with file.open("w") as f:
        print(n, start, budget, file=f)
        top = rng.uniform(5, 100)
        for a in range(n):
            print(f"{rng.random()*top:.3f}", length[a], price[a], output[a], file=f)
        for scale in [100, 1]:
            for a in range(n):
                print(" ".join("0" if a == b else f"{scale*rng.random():.3f}" for b in range(n)), file=f)
        print(len(edges), file=f)
        for u, v in edges + windows:
            print(u, v, file=f)
    return file
