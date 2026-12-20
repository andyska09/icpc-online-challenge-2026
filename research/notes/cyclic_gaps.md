# Cyclic transfers between pinned gaps

[Experiment 69](experiment_logs/69_cyclic_gaps.md) tests the third idea on the
[shortlist](search_shortlist.md#3-optimize-gaps-between-pins). We use 27 saved
pinned cases where every agent is either fixed in place or free across the whole
order: 12 `uniform-chains-pin10-edge` cases of size 400 from `mirror2`, 9
`block-chains-pinned-mid` cases (3 of size 500 from `judge_like`, 4 of size 400
from `mirror2`, 2 of size 500 from `plain`), 3 `uniform-layers-pinned-edge`
cases of size 500, and 3 `uniform-local-pinned-tight` cases of size 500.

Fresh v63 baselines scored 1009.979222 at 4.3 s and 1043.351278 at 30 s
(+3.304%) across these 27 cases. Search reads only the 4.3 s order and uses
deterministic steepest ascent for up to 25.7 extra seconds.

## Method

Split each order at its fixed agents into empty-boundary gaps. Two distinct gaps
never share an arc, so gain and risk add across gaps.

- For gaps up to the DP limit (`dp_cap` 8, 12, or 10), subset DP finds the best
  internal order under the current tangent score, including both joins to fixed
  agents and exact internal token cost.
- In `all` mode (`cap=999`, `dp_cap=10`), gaps larger than 10 remove one agent
  and insert the incoming agent at the best legal position in the remaining
  order.
- Every two-gap cycle adds the exact cross-block cost
  $\Delta O_{g_0}\Delta P_{g_1}$ for $g_0 < g_1$. Every three-gap cycle adds
  $\Delta O_{g_0}\Delta P_{g_1}+\Delta O_{g_0}\Delta P_{g_2}+\Delta O_{g_1}\Delta P_{g_2}$
  for $g_0 < g_1 < g_2$.
- Each candidate obeys all precedence rules between fixed agents, unmoved
  agents, and moved agents. The true score and budget decide acceptance.

The sanitizer build passed 179 exhaustive small pinned checks (matching exact
brute-force DP, single reinsertion, valid two-gap and three-gap cycle counts,
and exact integer gain, risk, and cost changes) plus 2 large cases. The
organizers' scorer checked all 162 arm outputs. All were valid with exact cost
and score matches.

## Single-pass diagnostic

Means per case from the 4.3 s v63 order, with no moves applied. Budget blocked
0 improving cycles in every row and family.

| Setting | Family | Elig gaps | Covered / Unpinned | Valid 2 | Imp 2 | Best 2 | Valid 3 | Imp 3 | Best 3 |
|:--|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| cap=8, dp=8 | uniform-chains-pin10-edge | 23.2 | 70.7 / 355.7 | 180.2 | 1.00 | +0.01308% | 654.1 | 0.50 | +0.00409% |
| cap=8, dp=8 | block-chains-pinned-mid | 3.8 | 7.8 / 440.3 | 14.6 | 0.11 | +0.00129% | 15.7 | 0.11 | +0.00201% |
| cap=8, dp=8 | uniform-layers-pinned-edge | 2.7 | 5.0 / 484.7 | 11.0 | 0.00 | +0.00000% | 25.0 | 0.00 | +0.00000% |
| cap=8, dp=8 | uniform-local-pinned-tight | 2.7 | 7.3 / 482.0 | 17.3 | 0.00 | +0.00000% | 38.3 | 0.00 | +0.00000% |
| cap=8, dp=8 | all (27) | 12.2 | 35.4 / 412.3 | 88.1 | 0.48 | +0.00624% | 303.0 | 0.26 | +0.00249% |
| cap=12, dp=12 | all (27) | 15.3 | 62.4 / 412.3 | 220.4 | 1.85 | +0.02532% | 1222.1 | 1.89 | +0.02941% |
| cap=999, dp=10 | uniform-chains-pin10-edge | 38.4 | 274.5 / 355.7 | 1544.4 | 5.33 | +0.08279% | 14737.8 | 6.50 | +0.07672% |
| cap=999, dp=10 | block-chains-pinned-mid | 13.6 | 216.0 / 440.3 | 1732.6 | 0.44 | +0.00670% | 15174.9 | 0.89 | +0.00758% |
| cap=999, dp=10 | uniform-layers-pinned-edge | 14.0 | 402.3 / 484.7 | 9675.7 | 15.00 | +0.10307% | 247644.3 | 31.00 | +0.09554% |
| cap=999, dp=10 | uniform-local-pinned-tight | 16.7 | 403.7 / 482.0 | 16492.7 | 85.67 | +0.16809% | 1321447.3 | 1152.00 | +0.22006% |
| cap=999, dp=10 | all (27) | 25.0 | 283.6 / 412.3 | 4171.5 | 13.70 | +0.06916% | 185951.9 | 134.63 | +0.07169% |

## Paired scores

Each score cell gives total-point change against fresh 4.3 s and 30 s v63.
Times and new joins are means per case.

| Family | cap8_2gap | cap8_3gap | cap12_3gap | all_2gap | all_3gap | all_3gap time / joins |
|:--|--:|--:|--:|--:|--:|--:|
| uniform-chains-pin10-edge (12) | +0.01614% / −3.63461% | +0.02108% / −3.62985% | +0.19299% / −3.46421% | +0.22277% / −3.43552% | +0.45002% / −3.21656% | 0.478 s / 43.5 |
| block-chains-pinned-mid (9) | +0.00316% / −1.73423% | +0.00172% / −1.73564% | +0.01096% / −1.72656% | +0.00898% / −1.72851% | +0.02455% / −1.71321% | 0.063 s / 7.9 |
| uniform-layers-pinned-edge (3) | +0.00000% / −3.18269% | +0.00000% / −3.18269% | +0.15573% / −3.03191% | +0.47099% / −2.72669% | +0.76652% / −2.44056% | 1.630 s / 60.0 |
| uniform-local-pinned-tight (3) | +0.03650% / −5.97005% | +0.03650% / −5.97005% | +0.03675% / −5.96982% | +1.56931% / −4.52928% | +2.50002% / −3.65445% | 9.707 s / 112.0 |
| all_chains (21) | +0.00953% / −2.67696% | +0.01123% / −2.67531% | +0.10037% / −2.58856% | +0.11399% / −2.57531% | +0.23353% / −2.45898% | 0.301 s / 28.2 |
| all (27) | +0.01214% / −3.18680% | +0.01342% / −3.18555% | +0.09775% / −3.10392% | +0.34778% / −2.86189% | +0.59516% / −2.62242% | 1.493 s / 41.1 |

## Decision

Stop the small-gap version (`cap=8`). It covers only 35.4 of 412.3 unpinned
agents on average and gains only +0.01342% over 4.3 s v63 (+0.01123% on pinned
chains).

Removing the gap cap reveals a large blind spot in v63. Deterministic
steepest ascent with `all_3gap` beat 4.3 s v63 on 24 of 27 cases (+0.59516%
overall, +0.45002% on `pin10` in 0.478 s, +0.76652% on `layers-pinned`, and
+2.50002% on `local-pinned`), nearly doubling `all_2gap` (+0.34778%). Still,
every arm lost to 30 s v63 on all 27 cases (−2.62242% overall for `all_3gap`).
So post-hoc cyclic gap transfers alone do not reach a 2% breakthrough. The real
lesson is that v63 lacks fast cross-pin moves with good reinsertion inside its
main search.
