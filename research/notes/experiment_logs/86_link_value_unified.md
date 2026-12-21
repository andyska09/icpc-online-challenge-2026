# 86_link_value_unified

**Question:** Does enabling weak-link cutting and list discounting on all non-chain low-risk inputs beat v74 across mirror3, mirror2, and mirror, and do rare flexible exchanges add extra gain?
**Setup:** The organizers' scorer compares orders with a fresh run of v74 at 4.3 seconds on mirror3 (25 screen, 75 fresh), mirror2 (100), and mirror (100).
**Test:** Enable weak links and list discounting whenever risk is below 800 and `cf` is false. Compare no exchanges (`both_all`), exchanges 1 in 32 draws (`both_ex32`), and exchanges 1 in 16 draws (`both_ex16`).
**Runs:** `uv run --offline experiments/86_link_value_unified/run.py ab`
**Answer:** `both_all` won 81 of 100 mirror3 cases and gained 0.3198% in total (+0.1239 ± 0.0152 points per case), improving all six families. Unguarded safety runs lost on mirror chains and high-cost-spread templates, so the promoted solver adds the guard `!ch && (0.5*tw - cmin) < 0.50*B`.

## Mirror3 Results (paired vs fresh v74 at 4.3 s)

| Variant | Split | Wins | Total change | Mean points ± SE | Max time |
|:--|:--|--:|--:|--:|--:|
| `both_all` | screen (25) | 19/25 | +0.2349% | +0.0910 ± 0.0246 | 4.319 s |
| `both_ex32` | screen (25) | 21/25 | +0.2824% | +0.1095 ± 0.0234 | 4.318 s |
| `both_ex16` | screen (25) | 19/25 | +0.2405% | +0.0932 ± 0.0276 | 4.322 s |
| `both_all` | fresh (75) | 62/75 | +0.3482% | +0.1349 ± 0.0185 | 4.319 s |
| `both_ex32` | fresh (75) | 58/75 | +0.3291% | +0.1275 ± 0.0181 | 4.325 s |
| `both_all` | all (100) | 81/100 | +0.3198% | +0.1239 ± 0.0152 | 4.319 s |
| `both_ex32` | all (100) | 79/100 | +0.3174% | +0.1230 ± 0.0148 | 4.325 s |

On all 100 mirror3 cases, `both_all` gained in F1 (8/8, +0.6727%, +0.2720 ± 0.0930), F2 (5/8, +0.2250%, +0.0973 ± 0.0495), F3 (25/32, +0.1822%, +0.0814 ± 0.0175), F4 (18/24, +0.3855%, +0.1347 ± 0.0368), F5 (15/16, +0.6212%, +0.1910 ± 0.0266), and F6 (10/12, +0.1223%, +0.0453 ± 0.0232).

## Unguarded Safety Runs (paired vs fresh v74 at 4.3 s)

| Set | Group | Wins | Total change | Mean points ± SE | Max time |
|:--|:--|--:|--:|--:|--:|
| mirror2 | all | 41/100 | −0.0517% | −0.0186 ± 0.0181 | 4.322 s |
| mirror2 | active | 11/32 | −0.0842% | −0.0275 ± 0.0300 | — |
| mirror2 | inactive | 30/68 | −0.0384% | −0.0145 ± 0.0228 | — |
| mirror | all | 41/100 | −0.1034% | −0.0384 ± 0.0219 | 4.322 s |
| mirror | active | 16/44 | −0.1462% | −0.0523 ± 0.0227 | — |
| mirror | inactive | 25/56 | −0.0719% | −0.0275 ± 0.0349 | — |

Active losses came from `chains` (`is_chain == true`, 0/25 on the judge) and `cost`/`many` (cost spread `(0.5*tw - cmin) / B` in `[0.67, 1.00]`, compared to `[0.08, 0.19]` across all 100 mirror3 cases). Adding `!ch && (0.5*tw - cmin) < 0.50*B` keeps 100/100 mirror3 cases active and turns off 0/24 `cost`, 0/16 `many`, and 0/56 `chains` cases across mirror and mirror2. The solver also renames `far` to `lim` in `drag_best` for Windows header safety and removes unused `sparse_gain`.

`tools/check_solver.py experiments/86_link_value_unified/main.cpp` returned `PASS` (52439 bytes, 0 warnings, 0 comments, sanitizers 130/130, small 1000/1000, dev 180/180, walk/arcs/chains PASS).

## Judge Result

Saved verbatim in `experiments/18_judge_match/judge_86.txt`. `v86` scored **902.118** on the judge, up from `v74` at **901.383** (+0.735 official, +0.738 sum of printed test scores, +0.082%, 15 wins / 9 losses / 1 tie, mean +0.0295 ± 0.0327 points per test). CPU time averaged 4035 ms (min 3531 ms on test 15, max 4281 ms on test 12).

| Family | Tests | Wins | Sum change | Mean ± SE | Notes |
|:--|--:|--:|--:|--:|:--|
| F1 | 2 | 1/2 | +0.0623 (+0.087%) | +0.0311 ± 0.4264 | T10 +0.4575 (+1.273%), T23 −0.3953 (−1.113%, 3562 ms vs 4250 ms) |
| F2 | 2 | 1/2 | −0.0019 (−0.002%) | −0.0010 ± 0.0643 | T06 −0.0653, T19 +0.0633 |
| F3 | 8 | 5/8 | +0.5887 (+0.173%) | +0.0736 ± 0.0556 | Matches mirror3 (+0.182%); T04 +0.3520 (+1.086%) |
| F4 | 6 | 2/6 | −0.1187 (−0.062%) | −0.0198 ± 0.0401 | T09 +0.1103, T16 −0.1687, T03 −0.0917 |
| F5 | 4 | 3/4 | +0.0807 (+0.070%) | +0.0202 ± 0.0320 | T12 +0.0729, T18 +0.0563, T05 −0.0703 |
| F6 | 3 | 3/3 | +0.1271 (+0.120%) | +0.0424 ± 0.0218 | Matches mirror3 (+0.122%); T08 +0.0827 |

