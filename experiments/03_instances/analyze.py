# /// script
# requires-python = ">=3.11"
# dependencies = ["numpy"]
# ///
import subprocess
import sys
from multiprocessing import Pool
from pathlib import Path

import numpy as np

HERE = Path(__file__).parent
SAMPLER, SCORER = 'scratch/bin/random_valid', 'scratch/bin/local_scorer'
ORDERS, SCORED = 1000, 10
TERMS = ['gain', 'cost', 'risk']


def read_instance(path):
    tokens = Path(path).read_text().split()
    n, l0, budget = int(tokens[0]), int(tokens[1]), int(tokens[2])
    agents = np.array(tokens[3:3 + 4 * n], dtype=float).reshape(n, 4)
    start = 3 + 4 * n
    s = np.array(tokens[start:start + n * n], dtype=float).reshape(n, n)
    r = np.array(tokens[start + n * n:start + 2 * n * n], dtype=float).reshape(n, n)
    o, pin, pout = (agents[:, k].astype(np.int64) for k in (1, 2, 3))
    return n, l0, budget, agents[:, 0].sum(), o, pin, pout, s, r


def score(path, order, tmp):
    tmp.write_text(' '.join(str(a + 1) for a in order) + '\n')
    out = subprocess.run([SCORER, path, str(tmp)], capture_output=True, text=True).stdout
    fields = dict(line.split(': ', 1) for line in out.strip().splitlines())
    if fields['valid'] != 'yes':
        return None
    return int(fields['cost'].split(' / ')[0]), float(fields['gain']), float(fields['risk']), float(fields['points'])


def analyze(args):
    path, family, variant, seed = args
    n, l0, budget, q, o, pin, pout, s, r = read_instance(path)
    hidden = Path(path).with_suffix('.hidden')
    run = subprocess.run([SAMPLER, path, str(hidden), seed, str(ORDERS)], capture_output=True, text=True, check=True)
    orders = np.array(run.stdout.split(), dtype=np.int64).reshape(ORDERS, n) - 1
    gain = s[orders[:, :-1], orders[:, 1:]].sum(axis=1)
    risk = r[orders[:, :-1], orders[:, 1:]].sum(axis=1)
    oo = o[orders]
    cost = (pin[orders] * (l0 + np.cumsum(oo, axis=1) - oo)).sum(axis=1) + (pout * o).sum()
    points = 100 * (q + gain) / (q + 100 * (n - 1)) * np.exp(-cost / budget) * np.exp(-0.002 * risk)
    spread = {'gain': np.std(np.log(q + gain)), 'cost': np.std(cost / budget), 'risk': np.std(0.002 * risk)}

    tmp = HERE / 'tmp' / (Path(path).stem + '.out')
    mismatches = 0
    picks = [int(np.argmax(points))] + list(range(0, ORDERS, ORDERS // (SCORED - 1)))[:SCORED - 1]
    for k in picks:
        got = score(path, orders[k], tmp)
        if got is None or got[0] != cost[k] or abs(got[1] - gain[k]) > 1e-5 or abs(got[2] - risk[k]) > 1e-5 \
                or abs(got[3] - points[k]) > 1e-9:
            mismatches += 1
    hidden_scored = score(path, np.array(hidden.read_text().split(), dtype=np.int64) - 1, tmp)
    tmp.unlink()
    return {'set': Path(path).parent.name, 'file': Path(path).name, 'family': family, 'variant': variant,
            'N': n, **{f'spread_{t}': spread[t] for t in TERMS},
            'hidden_valid': hidden_scored is not None, 'hidden_points': hidden_scored[3] if hidden_scored else 0.0,
            'random_points': points.mean(), 'best_points': points.max(),
            'scorer_mismatches': mismatches, 'scorer_checked': len(picks)}


def main():
    jobs = []
    for set_dir in sys.argv[1:]:
        rows = Path(set_dir, 'manifest.tsv').read_text().splitlines()[1:]
        for row in rows:
            file, family, variant, _n, _m, _budget, seed = row.split('\t')
            jobs.append((str(Path(set_dir, file)), family, variant, seed))
    (HERE / 'tmp').mkdir(exist_ok=True)
    with Pool(2) as pool:
        results = pool.map(analyze, jobs)

    keys = list(results[0])
    lines = ['\t'.join(keys)] + ['\t'.join(str(row[k]) for k in keys) for row in results]
    (HERE / 'per_instance.tsv').write_text('\n'.join(lines) + '\n')

    ok = all(row['hidden_valid'] and row['scorer_mismatches'] == 0 for row in results)
    print(f"hidden orders valid: {sum(row['hidden_valid'] for row in results)} / {len(results)}")
    print(f"scorer checks that match: {sum(row['scorer_checked'] - row['scorer_mismatches'] for row in results)}"
          f" / {sum(row['scorer_checked'] for row in results)}")
    print('| family | instances per set | sizes | spread ln(Q+G) | spread Cost/B | spread 0.002·E '
          '| instances that pass alone | hidden points | random points | best random points | check |')
    print('|:--|--:|:--|--:|--:|--:|--:|--:|--:|--:|:--|')

    def passes(family, spread):
        if family == 'mixed':
            return max(spread.values()) <= 2 * min(spread.values())
        return all(spread[family] >= 2 * spread[t] for t in TERMS if t != family)

    for family in ['gain', 'cost', 'risk', 'mixed']:
        rows = [row for row in results if row['family'] == family]
        mean = {t: np.mean([row[f'spread_{t}'] for row in rows]) for t in TERMS}
        passed = passes(family, mean)
        alone = sum(passes(family, {t: row[f'spread_{t}'] for t in TERMS}) for row in rows)
        largest = f'{alone} / {len(rows)}'
        ok = ok and passed
        sizes = '-'.join(str(n) for n in (min(row['N'] for row in rows), max(row['N'] for row in rows)))
        per_set = len(rows) // len(sys.argv[1:])
        print(f"| {family} | {per_set} | {sizes} | {mean['gain']:.4f} | {mean['cost']:.4f} | {mean['risk']:.4f} "
              f"| {largest} | {np.mean([row['hidden_points'] for row in rows]):.1f} "
              f"| {np.mean([row['random_points'] for row in rows]):.1f} "
              f"| {np.mean([row['best_points'] for row in rows]):.1f} | {'pass' if passed else 'FAIL'} |")
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
