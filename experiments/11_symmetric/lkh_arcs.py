"""Best order for the neighbour terms alone, by LKH-3 (inside elkai). An outside check for instances without
constraints where the cost hardly counts.

The weight of an arc is S / (Q + G0) - 0.002 R, the tangent form of the points. G0 is the gain to linearize at,
for example `g0` of scratch/bin/bound. Prints the order.
uv run --with elkai experiments/11_symmetric/lkh_arcs.py INSTANCE G0 [RUNS]
"""
import sys

import elkai


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    tokens = open(sys.argv[1]).read().split()
    g0 = float(sys.argv[2])
    runs = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    n = int(tokens[0])
    q = sum(float(tokens[3 + 4 * i]) for i in range(n))
    gain_at, risk_at = 3 + 4 * n, 3 + 4 * n + n * n
    scale = 1e9
    weight = [
        [
            0 if i == j else round(scale * (float(tokens[gain_at + i * n + j]) / (q + g0) - 0.002 * float(tokens[risk_at + i * n + j])))
            for j in range(n)
        ]
        for i in range(n)
    ]
    top = max(max(row) for row in weight)
    cost = [[0 if i == j else top - weight[i][j] for j in range(n)] + [0] for i in range(n)] + [[0] * (n + 1)]
    tour = elkai.DistanceMatrix(cost).solve_tsp(runs=runs)[:-1]
    at = tour.index(n)
    print(" ".join(str(a + 1) for a in tour[at + 1 :] + tour[:at]))


main()
