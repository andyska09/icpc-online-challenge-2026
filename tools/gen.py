# /// script
# requires-python = ">=3.11"
# dependencies = ["numpy"]
# ///
"""Write one test instance and a valid order for it.

usage: uv run tools/gen.py FAMILY VARIANT N SEED OUT_PREFIX

VARIANT is SHAPE-PREC-WIN-BUDGET, for example block-layers-pinned-tight.
Writes OUT_PREFIX.in and OUT_PREFIX.hidden and prints one manifest row:
file, family, variant, N, M, budget kind, seed.
Needs scratch/bin/random_valid (built from tools/random_valid.cpp).
"""
import subprocess
import sys
from pathlib import Path

import numpy as np

# Weight of the spread of each log term over random valid orders. The terms with the top
# weight keep their full spread, and the smallest of them sets the level. Each other term
# shrinks to weight * level.
FAMILIES = {
    'gain': {'gain': 1.0, 'cost': 0.2, 'risk': 0.2},
    'cost': {'gain': 0.2, 'cost': 1.0, 'risk': 0.2},
    'risk': {'gain': 0.2, 'cost': 0.2, 'risk': 1.0},
    'mixed': {'gain': 1.0, 'cost': 1.0, 'risk': 1.0},
}
CALIBRATION_ORDERS = 200
MAX_BUDGET = 10**15
MAX_L0 = 200000
SAMPLER = Path(__file__).resolve().parent.parent / 'scratch/bin/random_valid'


def log_uniform(rng, lo, hi, size):
    return np.exp(rng.uniform(np.log(lo), np.log(hi), size))


# Shapes: two matrices of goodness in [0, 1]. S = 100 * good_s, R = 1 - good_r.

def shape_uniform(rng, n, roles):
    return rng.random((n, n)), rng.random((n, n))


def shape_block(rng, n, roles):
    k = roles.max() + 1

    def one():
        return np.clip(rng.random((k, k))[roles][:, roles] + rng.normal(0, 0.1, (n, n)), 0, 1)

    return one(), one()


def shape_sparse(rng, n, roles):
    """Most transitions bad, about 5 good successors per agent."""

    def one():
        x = 0.1 * rng.random((n, n))
        good = rng.random((n, n)) < min(0.5, 5 / n)
        x[good] = 0.5 + 0.5 * rng.random(good.sum())
        return x

    return one(), one()


def shape_corr(rng, n, roles):
    """A high gain comes with a high risk."""
    x = rng.random((n, n))
    return x, 1 - np.clip(x + rng.normal(0, 0.15, (n, n)), 0, 1)


# Agents: Q, O, p_in, p_out.

def agents_iid(rng, n, roles):
    q = rng.uniform(0, rng.uniform(5, 100), n)
    o = rng.integers(0, 50001, n)
    pin = np.rint(log_uniform(rng, 1, 10000, n))
    pout = np.rint(log_uniform(rng, 1, 10000, n))
    return q, o, pin, pout


def agents_role(rng, n, roles):
    k = roles.max() + 1

    def per_role(lo, hi):
        return np.clip(np.rint(log_uniform(rng, lo, hi, k)[roles] * rng.uniform(0.5, 1.5, n)), lo, hi)

    q = np.clip(rng.uniform(0, 100, k)[roles] + rng.normal(0, 10, n), 0, 100)
    return q, per_role(10, 50000), per_role(1, 10000), per_role(1, 10000)


# Precedence: pairs (i, j) of planted positions, i < j.

def sample(rng, candidates, m):
    candidates = sorted(candidates)
    m = min(m, len(candidates))
    return [candidates[k] for k in rng.choice(len(candidates), m, replace=False)]


def random_position_pairs(rng, n, m):
    m = min(m, n * (n - 1) // 2)
    pairs = set()
    while len(pairs) < m:
        a, b = rng.integers(0, n, (2, 2 * m))
        pairs.update((int(min(x, y)), int(max(x, y))) for x, y in zip(a, b) if x != y)
    return sample(rng, pairs, m)


def prec_none(rng, n):
    return []


def prec_pairs(rng, n):
    return random_position_pairs(rng, n, n // 2)


def prec_many(rng, n):
    return random_position_pairs(rng, n, min(5000, 10 * n, n * (n - 1) // 4))


def prec_chains(rng, n):
    chain = rng.integers(0, max(2, n // 20), n)
    pairs = []
    for c in np.unique(chain):
        members = np.flatnonzero(chain == c)
        pairs += [(int(i), int(j)) for i, j in zip(members, members[1:])]
    return pairs


def prec_layers(rng, n):
    layer = np.arange(n) * min(5, n) // n
    candidates = [(i, j) for i in range(n) for j in range(i + 1, n) if layer[j] == layer[i] + 1]
    return sample(rng, candidates, min(5000, 6 * n))


def prec_local(rng, n):
    candidates = [(i, i + g) for g in (1, 2, 3) for i in range(n - g)]
    return sample(rng, candidates, n)


# Position intervals around the planted positions pos (1-based).

def win_full(rng, pos, n):
    return np.ones(n, dtype=np.int64), np.full(n, n, dtype=np.int64)


def win_wide(rng, pos, n):
    return (np.maximum(1, pos - rng.integers(0, n // 2 + 1, n)),
            np.minimum(n, pos + rng.integers(0, n // 2 + 1, n)))


def win_narrow(rng, pos, n):
    return np.maximum(1, pos - rng.integers(0, 6, n)), np.minimum(n, pos + rng.integers(0, 6, n))


def win_pin(rng, pos, n):
    return pos.copy(), pos.copy()


def win_pinned(rng, pos, n):
    """All free, but the first, the last and about 3% of the agents are fixed."""
    lo, hi = win_full(rng, pos, n)
    fixed = (pos == 1) | (pos == n) | (rng.random(n) < 0.03)
    lo[fixed] = hi[fixed] = pos[fixed]
    return lo, hi


def win_mixed(rng, pos, n):
    lo, hi = win_full(rng, pos, n)
    pick = rng.choice(4, n, p=[0.5, 0.3, 0.15, 0.05])
    for k, f in enumerate([win_full, win_wide, win_narrow, win_pin]):
        l, h = f(rng, pos, n)
        lo[pick == k], hi[pick == k] = l[pick == k], h[pick == k]
    return lo, hi


# Budget from the cost of the planted order (ch) and of the cost-greedy order (cc <= ch).
BUDGETS = {
    'loose': lambda ch, cc: ch * 10,
    'mid': lambda ch, cc: ch * 5 // 3,
    'edge': lambda ch, cc: ch,
    'tight': lambda ch, cc: cc + (ch - cc) // 5,
    'exact': lambda ch, cc: cc,
}

SHAPES = {'uniform': shape_uniform, 'block': shape_block, 'sparse': shape_sparse, 'corr': shape_corr}
AGENTS = {'uniform': agents_iid, 'block': agents_role, 'sparse': agents_iid, 'corr': agents_iid}
PRECS = {'none': prec_none, 'pairs': prec_pairs, 'many': prec_many, 'chains': prec_chains,
         'layers': prec_layers, 'local': prec_local}
WINS = {'full': win_full, 'wide': win_wide, 'narrow': win_narrow, 'pinned': win_pinned,
        'mixed': win_mixed}


def costs(orders, l0, o, pin, pout):
    oo = o[orders]
    t = l0 + np.cumsum(oo, axis=-1) - oo
    return (pin[orders] * t).sum(axis=-1) + (pout * o).sum()


def cost_greedy(order, o, pin, adj, lo, hi):
    """Swap neighbours while it lowers the cost and keeps the order valid."""
    order = order.copy()
    changed = True
    while changed:
        changed = False
        for start in (0, 1):
            k = np.arange(start, len(order) - 1, 2)
            a, b = order[k], order[k + 1]
            ok = (pin[a] * o[b] < pin[b] * o[a]) & ~adj[a, b] & (lo[b] <= k + 1) & (hi[a] >= k + 2)
            if ok.any():
                order[k[ok]], order[k[ok] + 1] = b[ok], a[ok]
                changed = True
    return order


def cost_inputs(k, o_full, l0_full):
    """Shrink the part of the cost that the order changes: shorter outputs, longer request."""
    return np.rint(k * o_full).astype(np.int64), int(round(MAX_L0 - k * (MAX_L0 - l0_full)))


def path_spreads(q, s, r, orders):
    g = s[orders[:, :-1], orders[:, 1:]].sum(axis=1)
    e = r[orders[:, :-1], orders[:, 1:]].sum(axis=1)
    return np.std(np.log(q.sum() + g)), np.std(0.002 * e)


def calibrate(weights, full, cost_spread):
    """Factors for S and R and the cost knob k, so that each spread meets its target."""
    top = max(weights.values())
    level = min(full[t] for t in weights if weights[t] == top)
    target = {t: weights[t] * level for t in weights}
    factor = {t: min(1.0, target[t] / full[t]) if full[t] > 0 else 1.0 for t in weights}
    k_lo, k_hi = 0.0, 1.0
    if factor['cost'] == 1:
        k_lo = 1.0
    for _ in range(30 if k_lo < 1 else 0):
        k = (k_lo + k_hi) / 2
        k_lo, k_hi = (k, k_hi) if cost_spread(k) <= target['cost'] else (k_lo, k)
    return factor['gain'], factor['risk'], k_lo


def shrink(x, k):
    """Pull the values off the diagonal toward their mean by the factor k."""
    off = ~np.eye(len(x), dtype=bool)
    m = x[off].mean()
    y = m + k * (x - m)
    y[~off] = 0
    return y


def reals(x, hi, trim):
    x = np.minimum(np.round(x, 3), hi)
    text = np.char.mod('%.3f', np.where(x > 0, x, 0.0))
    return np.char.rstrip(np.char.rstrip(text, '0'), '.') if trim else text


def write(prefix, budget, l0, q, o, pin, pout, s, r, edges, lo, hi, hidden, trim):
    n = len(q)
    q_text, s_text, r_text = reals(q, 100, trim), reals(s, 100, trim), reals(r, 1, trim)
    lines = [f'{n} {l0} {budget}']
    lines += [f'{q_text[i]} {o[i]} {pin[i]} {pout[i]}' for i in range(n)]
    lines += [' '.join(row) for row in s_text]
    lines += [' '.join(row) for row in r_text]
    lines += [str(len(edges))] + [f'{u + 1} {v + 1}' for u, v in edges]
    lines += [f'{lo[i]} {hi[i]}' for i in range(n)]
    Path(prefix + '.in').write_text('\n'.join(lines) + '\n')
    Path(prefix + '.hidden').write_text(' '.join(str(a + 1) for a in hidden) + '\n')


def sample_valid(prefix, seed, count):
    out = subprocess.run([str(SAMPLER), prefix + '.in', prefix + '.hidden', str(seed), str(count)],
                         capture_output=True, text=True, check=True).stdout
    return np.array(out.split(), dtype=np.int64).reshape(count, -1) - 1


def main():
    family, variant, prefix = sys.argv[1], sys.argv[2], sys.argv[5]
    n, seed = int(sys.argv[3]), int(sys.argv[4])
    shape, prec, win, budget_kind = variant.split('-')
    rng = np.random.default_rng(seed)
    trim = seed % 2 == 1

    roles = rng.integers(0, rng.integers(3, 9), n)
    good_s, good_r = SHAPES[shape](rng, n, roles)
    s, r = 100 * good_s, 1 - good_r
    np.fill_diagonal(s, 0)
    np.fill_diagonal(r, 0)
    q, o_full, pin, pout = AGENTS[shape](rng, n, roles)
    o_full, pin, pout = (np.asarray(x, dtype=np.int64) for x in (o_full, pin, pout))
    l0_full = int(np.clip(np.rint(log_uniform(rng, 1, MAX_L0, 1))[0], 1, MAX_L0))

    planted = rng.permutation(n)
    pos = np.empty(n, dtype=np.int64)
    pos[planted] = np.arange(1, n + 1)
    edges = [(planted[i], planted[j]) for i, j in PRECS[prec](rng, n)]
    edges = [edges[k] for k in rng.permutation(len(edges))]
    adj = np.zeros((n, n), dtype=bool)
    for u, v in edges:
        adj[u, v] = True
    lo, hi = WINS[win](rng, pos, n)

    def budget_for(o, l0, greedy):
        ch, cc = int(costs(planted, l0, o, pin, pout)), int(costs(greedy, l0, o, pin, pout))
        return min(MAX_BUDGET, BUDGETS[budget_kind](ch, cc))

    # The valid orders hardly change with the cost knob (the budget follows the costs of the
    # planted and greedy orders), so one sample of them serves the whole calibration.
    greedy_full = cost_greedy(planted, o_full, pin, adj, lo, hi)
    write(prefix, budget_for(o_full, l0_full, greedy_full), l0_full, q, o_full, pin, pout, s, r,
          edges, lo, hi, greedy_full, trim)
    orders = sample_valid(prefix, seed + 10**6, CALIBRATION_ORDERS)

    def cost_spread(k):
        o, l0 = cost_inputs(k, o_full, l0_full)
        return np.std(costs(orders, l0, o, pin, pout) / budget_for(o, l0, greedy_full))

    gain_full, risk_full = path_spreads(q, s, r, orders)
    full = {'gain': gain_full, 'cost': cost_spread(1.0), 'risk': risk_full}
    k_s, k_r, k_o = calibrate(FAMILIES[family], full, cost_spread)
    s, r = shrink(s, k_s), shrink(r, k_r)
    o, l0 = cost_inputs(k_o, o_full, l0_full)
    hidden = cost_greedy(planted, o, pin, adj, lo, hi)
    budget = budget_for(o, l0, hidden)

    hidden_pos = np.empty(n, dtype=np.int64)
    hidden_pos[hidden] = np.arange(1, n + 1)
    assert all(hidden_pos[u] < hidden_pos[v] for u, v in edges)
    assert np.all((lo <= hidden_pos) & (hidden_pos <= hi))
    assert 1 <= int(costs(hidden, l0, o, pin, pout)) <= budget <= MAX_BUDGET
    write(prefix, budget, l0, q, o, pin, pout, s, r, edges, lo, hi, hidden, trim)
    print('\t'.join([Path(prefix).name + '.in', family, variant, str(n), str(len(edges)),
                     budget_kind, str(seed)]))


if __name__ == '__main__':
    main()
