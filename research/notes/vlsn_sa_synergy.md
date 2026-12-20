# VLSN-SA synergy

[Experiment 72](experiment_logs/72_vlsn_sa_synergy.md) tests a safe
cost-relocation prefilter in `BucketVlsn`, late-scheduled alternating VLSN and
cold SA polish, and four SA core upgrades across the 48 benchmark cases from
`tools/reconstruction.py`. Fresh paired v63 baselines scored 1695.622554 at
4.3 s (mean 4.326 s, max 4.521 s) and 1722.152088 at 30 s (+1.565%, max
30.038 s).

## Method

- Safe cost-relocation prefilter in `BucketVlsn::build_graph`: skip candidate
  `(g, ain)` before the Meet-in-the-Middle loop when `cost_reloc + max_swing +
  max_diag < -0.02`.
- Late-scheduled alternating loop (`late_vlsn`, 4.3 s): Stage 1 runs pure SA
  for 0.65 of the budget on constrained cases (0.90 on `all_full`). Stage 2
  alternates `BucketVlsn` bursts (up to 0.35 s, switching `s_max` from 7 to 8
  after 8 dry rounds) and 0.18 s cold SA polish (`HOT_POLISH = 0.015`, 0.15 s
  on `all_full`).
- Four SA core upgrades (`vlsn_fast_sa`, 4.3 s): early `block_valid` pruning,
  pin-filtered `pair_move_v2`, cross-barrier equal-length block swaps
  (`L = 1, 2, 3`, `swap_blocks_*`), and position-aware candidate lists
  `build_lists_v2` on `!all_full`.
- Post-hoc alternating pass (`iter_post`): from fresh paired 4.3 s v63,
  alternate `BucketVlsn` (up to 1.0 s or 15 dry rounds, `s_max` 7 then 8) and
  0.40 s cold SA polish (`fast_sa = 1`, `HOT_POLISH = 0.015`) for up to 10.0 s.

The sanitizer build passed 169 exhaustive small checks (`swap_blocks_*`,
`pair_move_v2`, and prefilter safety), 2 large `solve 0.6 1` smoke checks, and
2 large `test` checks (confirming the prefilter drops zero arcs with
`g_tilde > -0.01`). Compiler output had zero warnings and zero comments. The
organizers' scorer checked all 192 outputs valid, with `late_vlsn` max 4.410 s,
`vlsn_fast_sa` max 4.404 s, and `iter_post` max 10.057 s.

## Results

Each cell gives total-point change against fresh paired 4.3 s and 30 s v63.

| Method | Points on 48 | vs 4.3 s | vs 30 s | Paired mean ± SE | Wins vs 4.3 s / 30 s | Mean time | Max time |
|:--|--:|--:|--:|--:|--:|--:|--:|
| v63 at 4.3 s | 1695.622554 | — | −1.541% | — | — | 4.326 s | 4.521 s |
| v63 at 30 s | 1722.152088 | +1.565% | — | — | — | 30.038 s | 30.038 s |
| late_vlsn (4.3 s) | 1701.837698 | +0.36654% | −1.17959% | +0.2869%±0.1928% | 28 / 3 | 4.324 s | 4.410 s |
| vlsn_fast_sa (4.3 s) | 1706.132593 | +0.61983% | −0.93020% | +0.4885%±0.2688% | 28 / 9 | 4.325 s | 4.404 s |
| iter_post (10 s) | 1710.074557 | +0.85231% | −0.70130% | +0.7221%±0.1862% | 44 / 5 | 3.464 s | 10.057 s |

In `iter_post`, runs averaged 107.42 rounds, 9.75 winning rounds, 12.52
applied cycles, mean cycle length 2.78 (mean max 4.96), 0.00 budget retries,
1.27 SA wins, 74.23 changed joins, 52.92 over 7, 41.06 over 15, and 41.75
agents displaced over 7.

| Family | Cases | late_vlsn vs 4.3 s / 30 s | wins | vlsn_fast_sa vs 4.3 s / 30 s | wins | iter_post vs 4.3 s / 30 s | wins |
|:--|--:|--:|--:|--:|--:|--:|--:|
| block-chains-pinned-mid | 3 | −0.79221% / −1.87004% | 0 / 0 | −2.67615% / −3.73351% | 0 / 0 | +0.09332% / −0.99413% | 3 / 0 |
| corr-pairs-wide-tight | 3 | +0.00759% / −0.45705% | 1 / 0 | +0.50999% / +0.04301% | 3 / 2 | +0.12657% / −0.33863% | 3 / 0 |
| safe-pairs-wide-edge | 3 | −0.33895% / −1.12988% | 1 / 0 | +0.37254% / −0.42404% | 2 / 1 | +0.28891% / −0.50700% | 3 / 0 |
| sparse-none-full-edge | 3 | −0.18548% / −0.49562% | 1 / 0 | −0.67158% / −0.98020% | 1 / 0 | +0.00359% / −0.30713% | 1 / 1 |
| uniform-chains-full-edge | 3 | −0.29334% / −1.58544% | 1 / 0 | −0.38739% / −1.67827% | 2 / 0 | +0.04022% / −1.25620% | 2 / 0 |
| uniform-chains-pin10-edge | 12 | +0.17856% / −1.39196% | 10 / 0 | −0.17545% / −1.74041% | 5 / 0 | +0.53883% / −1.03733% | 12 / 0 |
| uniform-layers-full-edge | 3 | −0.39797% / −1.06435% | 1 / 0 | −0.11735% / −0.78561% | 1 / 0 | +0.15712% / −0.51297% | 3 / 1 |
| uniform-layers-pinned-edge | 3 | −0.08171% / −1.93302% | 1 / 0 | +0.67922% / −1.18619% | 2 / 0 | +0.51770% / −1.34472% | 3 / 0 |
| uniform-local-pinned-tight | 3 | +0.61901% / −2.05284% | 2 / 0 | +1.92985% / −0.77680% | 3 / 0 | +1.78463% / −0.91817% | 3 / 0 |
| uniform-many-full-edge | 3 | +0.04674% / −1.03505% | 2 / 0 | +0.24035% / −0.84353% | 1 / 0 | +0.08570% / −0.99651% | 2 / 0 |
| uniform-many-mixed-tight | 3 | +0.70321% / −0.66444% | 2 / 0 | +0.75415% / −0.61419% | 2 / 0 | +0.55471% / −0.81092% | 3 / 0 |
| uniform-none-mixed-edge | 3 | +3.92514% / +0.56700% | 3 / 3 | +5.05379% / +1.65917% | 3 / 3 | +4.83193% / +1.44448% | 3 / 3 |
| uniform-none-wide-edge | 3 | +0.50182% / −1.25835% | 3 / 0 | +2.66266% / +0.86466% | 3 / 3 | +0.78032% / −0.98473% | 3 / 0 |

At 4.3 s, `vlsn_fast_sa` beat 30 s v63 on 3 entire families (9 of 48 cases):
`uniform-none-mixed-edge` (+5.05379% vs 4.3 s, +1.65917% above 30 s, 3/3),
`uniform-none-wide-edge` (+2.66266% vs 4.3 s, +0.86466% above 30 s, 3/3), and
`corr-pairs-wide-tight` (+0.50999% vs 4.3 s, +0.04301% above 30 s, 2/3). It
also beat the 14.3 s total `iter_post` run on 8 of 13 families.

## Decision

Promote to Experiment 73 to fix three concrete bugs and run a clean 6-arm
ablation at 4.3 s. `vlsn_fast_sa` dropped −2.67615% on
`block-chains-pinned-mid` (and both arms dropped −2.6% on `s51589`) because:

1. Calling the full $O(n)$ `block_valid` loop before $O(1)$ `block_cost` and
   `block_change` slowed SA throughput on long spans and `all_full`.
2. `build_lists_v2` replaced the global Smith `penalty[e]` on `cost_first`
   (`pinned_chains()`) cases, gaining +241.561 on `s4087` and +497.189 on
   `s4088` while leaving token cost +10.2B and +17.6B above `base`.
3. Cutting Stage 1 SA to 65% starved `cost_first` descent, and spending 10%
   on VLSN hurt `all_full`.
