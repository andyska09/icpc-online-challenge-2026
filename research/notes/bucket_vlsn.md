# Bucket cyclic-exchange VLSN

[Experiment 71](experiment_logs/71_bucket_vlsn.md) tests shifted bucket
partitions with exact Meet-in-the-Middle DP, Johnson vertex potentials, and
Raney positive-prefix beam search across the 48 benchmark cases from
`tools/reconstruction.py`. Fresh paired v63 baselines scored 1685.517099 at
4.3 s (mean 4.325 s, max 4.345 s) and 1720.897654 at 30 s (+2.099%).

## Method

Split the current order into buckets of size up to `s_max = 7` around literal
pins and low-regret pseudo-pin walls (switching to `s_max = 8` after 25 dry
rounds in `post`).

- For each bucket and incoming agent, run exact Meet-in-the-Middle forward
  and backward DP (`F[M][last]`, `R[C][first]`) so the incoming agent splices
  anywhere inside the reordered bucket.
- Add the exact midpoint-corrected arc cost and Johnson vertex potential shift
  $\psi(a_{\text{in}}) - \psi(a_{\text{out}})$ to each improvement-graph arc.
- Find subset-disjoint cycles of length 2 to 14 with a Raney positive-prefix
  beam search (`W_BEAM = 24`, `FAN = 16`). Defer DP materialization and
  deduplicate canonical cycles, then check full multi-cycle feasibility with
  `active_ok`.

The sanitizer build passed 169 exhaustive small checks, 2 large `test` checks,
and 2 large `hybrid 0.4` smoke checks, with zero compiler warnings and zero
comments. Deferring DP materialization cut mean single-round time by 4.8x
from 70.82 ms to 14.70 ms (`uniform-layers-pinned-edge` dropped 35x from
271.84 ms to 7.86 ms; `uniform-none-mixed-edge` dropped 9.3x from 651.55 ms
to 70.41 ms). The organizers' scorer checked all `base`, `hybrid4`, and `post`
outputs valid, with `hybrid4` finishing in at most 4.398 s.

## Results

Each cell gives total-point change against fresh paired 4.3 s and 30 s v63.
Mean time and changed joins are per case.

| Method | Points on 48 | vs 4.3 s | vs 30 s | Wins vs 4.3 s / 30 s | Mean time | Max time |
|:--|--:|--:|--:|--:|--:|--:|
| v63 at 4.3 s | 1685.517099 | — | −2.056% | — | 4.325 s | 4.345 s |
| v63 at 30 s | 1720.897654 | +2.099% | — | — | 30.034 s | 30.034 s |
| post (no SA) | 1699.921761 | +0.85461% | −1.21889% | 42 / 3 | 2.880 s | 11.688 s |
| hybrid4 (4.3 s) | 1688.814852 | +0.19565% | −1.86431% | 33 / 0 | 4.324 s | 4.398 s |

In `post`, runs averaged 169.33 rounds, 14.56 winning rounds, 18.27 applied
cycles, mean cycle length 3.31 (mean max 6.50), 0.00 budget retries, 79.40
changed joins, 54.21 over 7, 42.29 over 15, and 31.31 agents displaced over 7.

| Family | Cases | post vs 4.3 s / 30 s | post wins / time | post chg / max k | hybrid4 vs 4.3 s / 30 s | hybrid4 wins |
|:--|--:|--:|--:|--:|--:|--:|
| block-chains-pinned-mid | 3 | +0.22458% / −1.12827% | 3 / 2.015 s | 66.33 / 6.00 | −0.06814% / −1.41704% | 2 |
| corr-pairs-wide-tight | 3 | +0.21593% / −0.75969% | 3 / 6.130 s | 74.67 / 5.67 | −0.00735% / −0.98080% | 2 |
| safe-pairs-wide-edge | 3 | +0.06871% / −1.86483% | 3 / 4.116 s | 25.00 / 5.67 | −0.60597% / −2.52648% | 1 |
| sparse-none-full-edge | 3 | +0.00000% / −0.88505% | 0 / 5.436 s | 0.00 / 0.00 | +0.00510% / −0.88000% | 1 |
| uniform-chains-full-edge | 3 | +0.05051% / −1.68617% | 3 / 0.795 s | 8.67 / 2.67 | +0.27375% / −1.46680% | 2 |
| uniform-chains-pin10-edge | 12 | +0.54716% / −1.95203% | 12 / 0.623 s | 73.92 / 6.75 | +0.57069% / −1.92908% | 10 |
| uniform-layers-full-edge | 3 | +0.02923% / −1.77763% | 2 / 1.082 s | 9.67 / 1.33 | +0.20621% / −1.60385% | 3 |
| uniform-layers-pinned-edge | 3 | +1.09890% / −1.92823% | 3 / 2.892 s | 117.67 / 9.00 | +1.31272% / −1.72081% | 3 |
| uniform-local-pinned-tight | 3 | +1.90399% / −0.94975% | 3 / 7.332 s | 171.67 / 12.33 | −0.70514% / −3.48582% | 1 |
| uniform-many-full-edge | 3 | +0.00379% / −1.17063% | 1 / 0.372 s | 3.67 / 1.33 | −0.32286% / −1.49344% | 1 |
| uniform-many-mixed-tight | 3 | +0.97586% / −0.83122% | 3 / 1.601 s | 130.00 / 8.67 | +0.98709% / −0.82019% | 3 |
| uniform-none-mixed-edge | 3 | +4.43377% / +1.45048% | 3 / 8.327 s | 290.00 / 14.00 | +0.17653% / −2.68514% | 2 |
| uniform-none-wide-edge | 3 | +0.41503% / −1.32355% | 3 / 3.489 s | 77.33 / 10.33 | −0.07725% / −1.80730% | 2 |

## Decision

Promote Bucket VLSN to Experiment 72. Post-hoc Bucket VLSN beats short v63 on
42 of 48 cases (+0.85461%) and beats 30 s v63 on all 3
`uniform-none-mixed-edge` cases (+1.45048% above 30 s v63, with 290.00 changed
joins and cycles up to length 14). The equal-time `hybrid4` arm lost on
`uniform-local-pinned-tight` (−0.70514%) and `safe-pairs-wide-edge` (−0.60597%)
because it spent its 25% VLSN budget too early while SA was still hot
(`frac = 0.25..0.65`). Experiment 72 moves VLSN to a late alternating loop with
cold SA polish and adds a safe cost-relocation prefilter plus four SA core
upgrades.
