# Independent-set assignment

[Experiment 70](experiment_logs/70_indep_lap.md) tests DAG-separated
independent-set linear assignment with rank-1 Frank-Wolfe and cycle extraction
across the 48 benchmark cases from `tools/reconstruction.py`. Fresh v63
baselines scored 1697.350905 at 4.3 s and 1719.852610 at 30 s (+1.326%).

## Method

Pick non-adjacent, unpinned blocks of equal length $L \in \{1, 2, 3\}$ from the
current order: singletons by topological-depth parity or random maximal
independent set, and random length-2 or length-3 blocks.

- Tighten each block's allowed holes against intervals and fixed precedence
  neighbors. Add exact cutpoints between ordered movable blocks so every
  matching in the bipartite graph stays valid with zero repair.
- Adjacency and fixed-movable token cost are exact linear terms. The
  movable-movable token cost is rank-1 bilinear, handled by 5 steps of
  Frank-Wolfe with exact 1D quadratic line search in $O(m)$ time.
- Solve each assignment with exact $O(m^3)$ Hungarian matching. Evaluate both
  the full matching and disjoint cycles extracted from it using true points
  and the hard budget.

The sanitizer build passed 202 exhaustive small checks (exact Hungarian
optimality, cutpoint validity, exact cost formula, and exact Frank-Wolfe
quadratic identity) plus 2 large cases. The organizers' scorer checked all 96
arm outputs valid, with `hybrid4` finishing in at most 4.347 s.

## Results

Each cell gives total-point change against fresh 4.3 s and 30 s v63. Mean time
and new joins are per case.

| Method | Points on 48 | vs 4.3 s | vs 30 s | Wins vs 4.3 s | Mean time | New joins |
|:--|--:|--:|--:|--:|--:|--:|
| v63 at 4.3 s | 1697.350905 | — | −1.308% | — | 4.336 s | — |
| v63 at 30 s | 1719.852610 | +1.326% | — | — | 30.031 s | — |
| post (no SA) | 1699.720561 | +0.13961% | −1.17057% | 8 | 0.081 s | 12.02 |
| hybrid4 (4.3 s) | 1695.932396 | −0.08357% | −1.39083% | 23 | 4.322 s | — |

In `post`, `L1_rnd` averaged 202.3 blocks, 53.2 legal holes per block, and
0.26 ms per pass.

| Family | Cases | post vs 4.3 s / 30 s | post wins / joins | hybrid4 vs 4.3 s / 30 s |
|:--|--:|--:|--:|--:|
| uniform-none-mixed-edge | 3 | +1.48961% / −0.45834% | 3 / 164.7 | +0.63168% / −1.29981% |
| uniform-local-pinned-tight | 3 | +0.09965% / −2.52615% | 1 / 19.7 | +0.00350% / −2.61979% |
| uniform-chains-pin10-edge | 12 | +0.01062% / −1.08705% | 2 / 1.3 | −0.38416% / −1.47751% |
| uniform-layers-pinned-edge | 3 | +0.00455% / −0.78528% | 1 / 1.3 | −0.86300% / −1.64598% |
| safe-pairs-wide-edge | 3 | +0.00014% / −1.33756% | 1 / 1.3 | −0.13849% / −1.47435% |
| uniform-chains-full-edge | 3 | +0.00000% / −1.43673% | 0 / 0.0 | +0.41674% / −1.02597% |
| uniform-layers-full-edge | 3 | +0.00000% / −1.67981% | 0 / 0.0 | +0.25007% / −1.43394% |
| other 6 families | 18 | +0.00000% | 0 / 0.0 | mixed (−0.309% to +0.071%) |

## Decision

Stop general cold-start singleton independent-set LAP. On
`uniform-none-mixed-edge`, `post` gained +1.48961% in 0.529 s mean (36.0 full
wins, 157.7 new joins over 7, 144.0 over 15, and 95.7 agents displaced over 7),
beating Experiment 68's 25.7 s width-12 result. On 8 of 13 families, it made 0
changes because fixing both neighbors of every singleton hole creates a double
wall that rarely breaks at convergence. Move to bucket cyclic exchange with
bucket size up to 7, where incoming agents splice anywhere inside a reordered
bucket.
