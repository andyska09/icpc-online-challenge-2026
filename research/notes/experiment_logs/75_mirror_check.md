# 75_mirror_check

**Question:** Do `instances/mirror` and `instances/mirror2` reproduce the judge's +0.06% gain of v74 over v63, or the +1.01% gain on the 48 cases?
**Setup:** Seed-parameterized builds of v63 and v74 order the agents of `instances/mirror` (100 instances, 3 seeds) and `instances/mirror2` (100 instances, 1 seed) at 4.3 s, and the organizers' scorer gives the points.
**Test:** v63 against v74, split by set, judge size group, switch, and variant.
**Runs:** `uv run experiments/75_mirror_check/run.py`
**Answer:** Yes: v74 gained +0.091% (paired +0.096% ± 0.064%, 63/37 wins) on `mirror` and +0.218% (+0.215% ± 0.056%, 63/37 wins) on `mirror2`, close to the judge's +0.056% (+0.063% ± 0.081%) and far below +1.010%, while losing on `block-chains-pinned-mid` (−0.400% ± 0.167%) and `uniform-local-pinned-exact` (−0.266% ± 0.162%) in `mirror`. All 800 outputs were valid (mean 4.340 s, max 4.559 s).

## Results

| Set | Group | Count | 25-test Δ | Total Δ | Paired mean ± SE | Wins / Losses |
|:--|:--|--:|--:|--:|--:|--:|
| judge | all | 25 | +0.504 | +0.056% | +0.063% ± 0.081% | 13 / 11 |
| judge | 0 MB | 13 | −0.201 | −0.039% | −0.051% ± 0.083% | 7 / 5 |
| judge | 3 MB | 12 | +0.706 | +0.181% | +0.188% ± 0.139% | 6 / 6 |
| `mirror` | all (3 seeds) | 100 | +0.835 | +0.091% | +0.096% ± 0.064% | 63 / 37 |
| `mirror` | small (0 MB tests) | 52 | +2.297 | +0.237% | +0.241% ± 0.078% | 39 / 13 |
| `mirror` | large (3 MB tests) | 48 | −0.749 | −0.086% | −0.062% ± 0.098% | 24 / 24 |
| `mirror` | `pn_pos = 0` | 24 | — | +0.306% | +0.289% ± 0.062% | 19 / 5 |
| `mirror` | `pn_pos = 1` | 76 | — | +0.027% | +0.035% ± 0.080% | 44 / 32 |
| `mirror` | `all_full = 1` | 20 | — | +0.312% | +0.294% ± 0.074% | 15 / 5 |
| `mirror` | `only_pins = 1` | 12 | — | +0.553% | +0.548% ± 0.234% | 9 / 3 |
| `mirror` | `only_prec = 1` | 12 | — | +0.411% | +0.421% ± 0.104% | 10 / 2 |
| `mirror` | `block-chains-pinned-mid` | 20 | — | −0.419% | −0.400% ± 0.167% | 5 / 15 |
| `mirror` | `uniform-local-pinned-exact` | 12 | — | −0.216% | −0.266% ± 0.162% | 4 / 8 |
| `mirror2` | all (1 seed) | 100 | +1.951 | +0.218% | +0.215% ± 0.056% | 63 / 37 |
| `mirror2` | small (`N <= 160`) | 52 | +1.285 | +0.131% | +0.138% ± 0.077% | 33 / 19 |
| `mirror2` | large (`N > 160`) | 48 | +2.673 | +0.331% | +0.299% ± 0.080% | 30 / 18 |
| `mirror2` | `pn_pos = 0` | 24 | — | +0.335% | +0.317% ± 0.106% | 16 / 8 |
| `mirror2` | `pn_pos = 1` | 76 | — | +0.181% | +0.183% ± 0.065% | 47 / 29 |
| `mirror2` | `cf = 1` (`pin10`) | 12 | — | +0.313% | +0.313% ± 0.196% | 8 / 4 |
| `mirror2` | `uniform-chains-full-edge` | 8 | — | +0.616% | +0.627% ± 0.253% | 6 / 2 |
| `mirror` | best-of-3 vs mean-of-3 (v74) | 100 | — | — | +0.377% (small +0.349%, large +0.408%) | — |
| `mirror` | best-of-3 vs mean-of-3 (v63) | 100 | — | — | +0.416% | — |
