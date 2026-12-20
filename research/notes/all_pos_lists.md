# All-cases position-aware lists

[Experiment 74](experiment_logs/74_all_pos_lists.md) unlocks position-aware
candidate lists across all 48 benchmark cases from `tools/reconstruction.py`
and gates late Bucket VLSN to pinned cases (`pins > 0`) with an 80–85% Stage 1
share. Fresh paired v63 baselines scored 1698.422553 at 4.3 s (mean 4.324 s,
max 4.505 s) and 1721.841591 at 30 s (+1.37887%, max 30.025 s).

## Method

- Run fast hoisted `build_lists_pos` on all 48 cases, including `all_full`
  DAGs and `cost_first` pinned chains, in two policies: `raw`
  (`list_policy = 0`, exact current-position `block_cost` everywhere) and
  `hyb` (`list_policy = 1`, `min(weight * penalty[e], pos_pen)` on
  `cost_first` and `raw` elsewhere).
- Keep strict $O(1)$ `block_bits_ok` pruning, cross-barrier equal-length block
  swaps (`L = 1, 2, 3`), and pin-filtered `pair_move_v2` on `!all_full`.
- Gate late alternating `BucketVlsn` (with safe cost-relocation prefilter)
  and 0.15 s cold SA polish (`HOT_POLISH = 0.015`) strictly to cases with
  `pins > 0` after `tighten()` and `n >= 20`: 85% Stage 1 (`vlsn85_raw`,
  `v_cap = 0.25 s`) and 80% Stage 1 (`vlsn80_hyb`, `v_cap = 0.30 s`). Run
  100% pure SA on zero-pin cases.

The sanitizer build passed 169 exhaustive small checks, 4 large `solve 0.6`
smoke checks, and 2 large `test` checks. Compiler output had zero warnings
and zero comments. The organizers' scorer checked all 240 paired outputs valid,
with `vlsn80_hyb` max time 4.332 s.

## Results

Each cell gives total-point change against fresh paired 4.3 s and 30 s v63.

| Method | Points on 48 | vs 4.3 s | vs 30 s | Paired mean ± SE | Wins vs 4.3 s / 30 s | Mean time | Max time |
|:--|--:|--:|--:|--:|--:|--:|--:|
| v63 at 4.3 s | 1698.422553 | — | −1.36012% | — | — | 4.324 s | 4.505 s |
| v63 at 30 s | 1721.841591 | +1.37887% | — | — | — | 30.025 s | 30.025 s |
| sa_all_raw | 1710.837638 | +0.73098% | −0.63908% | +0.7668%±0.2068% | 43 / 14 | 4.324 s | 4.529 s |
| sa_all_hyb | 1713.968737 | +0.91533% | −0.45723% | +0.8673%±0.1372% | 37 / 14 | 4.325 s | 4.435 s |
| vlsn85_raw | 1715.028783 | +0.97774% | −0.39567% | +0.9086%±0.1888% | 40 / 19 | 4.322 s | 4.413 s |
| vlsn80_hyb | 1715.571614 | +1.00971% | −0.36414% | +0.9412%±0.1627% | 39 / 15 | 4.321 s | 4.332 s |

Per-family gain vs fresh paired 4.3 s v63 (parentheses give wins vs 30 s v63):

| Family | n | sa_all_raw | sa_all_hyb | vlsn85_raw | vlsn80_hyb |
|:--|--:|--:|--:|--:|--:|
| block-chains-pinned-mid | 3 | +0.35233% (0) | +0.21564% (0) | +0.44292% (0) | +0.06733% (0) |
| corr-pairs-wide-tight | 3 | +0.90331% (3) | +0.57410% (2) | +0.75461% (3) | +0.55096% (1) |
| safe-pairs-wide-edge | 3 | +1.62098% (1) | +1.42211% (0) | +1.27368% (1) | +1.53983% (1) |
| sparse-none-full-edge | 3 | +0.17950% (0) | +0.11407% (0) | +0.11219% (0) | +0.11260% (0) |
| uniform-chains-full-edge | 3 | +0.18118% (0) | −0.18979% (0) | +0.31846% (0) | +0.01978% (0) |
| uniform-chains-pin10-edge | 12 | +0.42361% (0) | +0.29690% (0) | +0.12278% (2) | +0.57413% (1) |
| uniform-layers-full-edge | 3 | +1.76981% (3) | +1.75615% (3) | +2.08190% (3) | +1.90312% (3) |
| uniform-layers-pinned-edge | 3 | +2.00137% (0) | +2.04528% (2) | +1.83789% (1) | +0.69403% (1) |
| uniform-local-pinned-tight | 3 | −1.86260% (1) | +0.94224% (0) | +0.25335% (1) | +0.98789% (1) |
| uniform-many-full-edge | 3 | +1.20445% (1) | +1.31012% (2) | +1.01355% (0) | +0.79174% (0) |
| uniform-many-mixed-tight | 3 | +0.66388% (1) | +0.62685% (1) | +1.12758% (2) | +0.81876% (1) |
| uniform-none-mixed-edge | 3 | +1.33775% (1) | +1.52538% (1) | +2.62580% (3) | +2.94328% (3) |
| uniform-none-wide-edge | 3 | +2.07425% (3) | +2.32825% (3) | +2.22602% (3) | +2.24575% (3) |

Per-family gain vs fresh paired 30 s v63 (parentheses give wins vs 4.3 s v63):

| Family | n | sa_all_raw | sa_all_hyb | vlsn85_raw | vlsn80_hyb |
|:--|--:|--:|--:|--:|--:|
| block-chains-pinned-mid | 3 | −0.85361% (2) | −0.98866% (2) | −0.76410% (2) | −1.13519% (2) |
| corr-pairs-wide-tight | 3 | +0.43518% (3) | +0.10749% (3) | +0.28717% (3) | +0.08446% (3) |
| safe-pairs-wide-edge | 3 | −0.12296% (3) | −0.31842% (3) | −0.46430% (3) | −0.20271% (3) |
| sparse-none-full-edge | 3 | −0.50792% (2) | −0.57289% (2) | −0.57476% (1) | −0.57436% (2) |
| uniform-chains-full-edge | 3 | −0.79520% (3) | −1.16255% (1) | −0.65925% (3) | −0.95502% (1) |
| uniform-chains-pin10-edge | 12 | −1.06531% (10) | −1.19014% (6) | −1.36167% (8) | −0.91701% (9) |
| uniform-layers-full-edge | 3 | +0.62595% (3) | +0.61245% (3) | +0.93454% (3) | +0.75776% (3) |
| uniform-layers-pinned-edge | 3 | −0.12893% (3) | −0.08594% (2) | −0.28900% (3) | −1.40896% (2) |
| uniform-local-pinned-tight | 3 | −3.71235% (2) | −0.96037% (3) | −1.63628% (2) | −0.91559% (2) |
| uniform-many-full-edge | 3 | +0.05240% (3) | +0.15687% (3) | −0.13632% (3) | −0.35562% (3) |
| uniform-many-mixed-tight | 3 | −0.17636% (3) | −0.21308% (3) | +0.28347% (3) | −0.02277% (3) |
| uniform-none-mixed-edge | 3 | −0.18757% (3) | −0.00277% (3) | +1.08108% (3) | +1.39379% (3) |
| uniform-none-wide-edge | 3 | +0.46621% (3) | +0.71622% (3) | +0.61560% (3) | +0.63501% (3) |

## Decision

Promote `vlsn80_hyb` into `solver/main.cpp`. It closed 73% of the gap to 30 s
v63 at equal 4.3 s time, beat 4.3 s v63 on all 13 of 13 families with zero
negative families, beat 30 s v63 on 4 full families
(`uniform-none-mixed-edge` +1.39379%, `uniform-layers-full-edge` +0.75776%,
`uniform-none-wide-edge` +0.63501%, and `corr-pairs-wide-tight` +0.08446%),
and had the tightest max runtime (4.332 s).
