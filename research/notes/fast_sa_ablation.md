# Fast SA ablation

[Experiment 73](experiment_logs/73_fast_sa_ablation.md) fixes the three bugs
found in Experiment 72 and isolates each SA core upgrade plus adaptive late
Bucket VLSN across the 48 benchmark cases from `tools/reconstruction.py`.
Fresh paired v63 baselines scored 1697.234290 at 4.3 s (mean 4.324 s, max
4.386 s) and 1721.727451 at 30 s (+1.44312%, max 30.260 s).

## Method

- Replace the full $O(n)$ early `block_valid` call with the strict $O(1)$
  bitset check `block_bits_ok`, keeping full `block_valid` after $O(1)$
  `block_cost` and `block_change` and keeping `swap_valid` at the commit
  point.
- Keep `try_cross_pin_swap` (`L = 1, 2, 3`) and pin-filtered `pair_move_v2`
  on `!all_full` (`sa_swap`).
- Use fast hoisted `build_lists_pos` skipping `!arc_ok[e]` in two modes:
  `min` (`min(weight * penalty[e], pos_pen)`) and `raw` (`pos_pen`), both
  guarded off on `all_full` and `cost_first` (`sa_lmin`, `sa_lraw`).
- Add adaptive late Bucket VLSN (`vlsn_lmin`, `vlsn_lraw`): 100% pure SA on
  `all_full`, 85% Stage 1 on `!all_full && cost_first`, and 70% Stage 1 on
  `!all_full && !cost_first`, breaking a VLSN burst after 4 dry rounds to
  return to cold SA polish (`HOT_POLISH = 0.015`).

The sanitizer build passed 169 exhaustive small checks (`block_bits_ok`,
`swap_blocks_*`, hoisted `block_cost` identity, `build_lists_pos`,
`pair_move_v2`, and prefilter safety), 4 large `solve 0.6` smoke checks, and
2 large `test` checks. Compiler output had zero warnings and zero comments.
The organizers' scorer checked all 288 paired 4.3 s outputs valid, with max
time 4.406 s.

## Results

Each cell gives total-point change against fresh paired 4.3 s and 30 s v63.

| Method | Points on 48 | vs 4.3 s | vs 30 s | Paired mean ± SE | Wins vs 4.3 s / 30 s | Mean time | Max time |
|:--|--:|--:|--:|--:|--:|--:|--:|
| v63 at 4.3 s | 1697.234290 | — | −1.42259% | — | — | 4.324 s | 4.386 s |
| v63 at 30 s | 1721.727451 | +1.44312% | — | — | — | 30.260 s | 30.260 s |
| sa_swap | 1701.166818 | +0.23170% | −1.19419% | +0.1797%±0.1166% | 26 / 1 | 4.322 s | 4.406 s |
| sa_lmin | 1709.114185 | +0.69996% | −0.73259% | +0.5873%±0.1575% | 36 / 7 | 4.322 s | 4.386 s |
| sa_lraw | 1710.101252 | +0.75811% | −0.67526% | +0.6282%±0.1674% | 35 / 10 | 4.322 s | 4.365 s |
| vlsn_lmin | 1711.307313 | +0.82917% | −0.60521% | +0.6836%±0.1706% | 31 / 9 | 4.321 s | 4.338 s |
| vlsn_lraw | 1711.816083 | +0.85915% | −0.57566% | +0.7319%±0.1780% | 37 / 9 | 4.322 s | 4.392 s |

Per-family gain vs fresh paired 4.3 s v63 (parentheses give wins vs 30 s v63):

| Family | n | sa_swap | sa_lmin | sa_lraw | vlsn_lmin | vlsn_lraw |
|:--|--:|--:|--:|--:|--:|--:|
| block-chains-pinned-mid | 3 | −0.15241% (0) | +0.19921% (0) | +0.63986% (0) | +0.38361% (0) | −0.09583% (0) |
| corr-pairs-wide-tight | 3 | +0.10892% (0) | +0.60086% (1) | +0.86472% (3) | +0.59097% (1) | +0.77029% (1) |
| safe-pairs-wide-edge | 3 | +0.01564% (0) | +0.59326% (1) | +0.48521% (0) | +0.21052% (0) | +0.50949% (0) |
| sparse-none-full-edge | 3 | +0.40449% (0) | +0.06833% (0) | +0.17669% (0) | +0.07207% (0) | +0.44889% (1) |
| uniform-chains-full-edge | 3 | −0.59347% (0) | −0.28132% (0) | −0.37995% (0) | −0.28218% (0) | −0.19670% (0) |
| uniform-chains-pin10-edge | 12 | −0.05233% (0) | +0.07520% (1) | −0.13881% (0) | +0.20654% (1) | +0.25651% (0) |
| uniform-layers-full-edge | 3 | −0.21071% (0) | −0.31803% (0) | +0.22053% (0) | −0.36498% (0) | −0.36809% (0) |
| uniform-layers-pinned-edge | 3 | +0.64610% (0) | +1.34407% (0) | +1.32498% (1) | +1.01372% (0) | +1.35173% (1) |
| uniform-local-pinned-tight | 3 | +0.68384% (0) | +2.21731% (0) | +1.74616% (1) | +2.21079% (0) | +2.32915% (0) |
| uniform-many-full-edge | 3 | −0.06469% (0) | −0.25446% (0) | +0.03102% (0) | −0.25164% (0) | −0.23461% (0) |
| uniform-many-mixed-tight | 3 | +0.17444% (0) | +0.27060% (1) | +0.13575% (0) | +0.62600% (1) | +0.39426% (0) |
| uniform-none-mixed-edge | 3 | +1.95095% (1) | +2.20113% (1) | +2.58390% (2) | +3.60175% (3) | +3.53709% (3) |
| uniform-none-wide-edge | 3 | +0.17714% (0) | +2.40957% (2) | +2.78088% (3) | +2.26402% (3) | +2.20588% (3) |

Per-family gain vs fresh paired 30 s v63 (parentheses give wins vs 4.3 s v63):

| Family | n | sa_swap | sa_lmin | sa_lraw | vlsn_lmin | vlsn_lraw |
|:--|--:|--:|--:|--:|--:|--:|
| block-chains-pinned-mid | 3 | −1.46453% (1) | −1.11752% (3) | −0.68266% (3) | −0.93555% (2) | −1.40869% (1) |
| corr-pairs-wide-tight | 3 | −0.65234% (2) | −0.16414% (3) | +0.09771% (3) | −0.17396% (3) | +0.00400% (3) |
| safe-pairs-wide-edge | 3 | −0.96939% (1) | −0.39746% (3) | −0.50445% (3) | −0.77644% (2) | −0.48040% (3) |
| sparse-none-full-edge | 3 | −0.37084% (3) | −0.70440% (3) | −0.59688% (2) | −0.70069% (1) | −0.32679% (3) |
| uniform-chains-full-edge | 3 | −1.30957% (1) | −0.99967% (1) | −1.09758% (0) | −1.00052% (1) | −0.91566% (2) |
| uniform-chains-pin10-edge | 12 | −1.37786% (4) | −1.25202% (7) | −1.46319% (6) | −1.12242% (7) | −1.07311% (9) |
| uniform-layers-full-edge | 3 | −1.49171% (2) | −1.59765% (1) | −1.06600% (2) | −1.64400% (0) | −1.64707% (0) |
| uniform-layers-pinned-edge | 3 | −0.94184% (2) | −0.25489% (3) | −0.27368% (2) | −0.58003% (2) | −0.24735% (3) |
| uniform-local-pinned-tight | 3 | −2.31047% (2) | −0.82261% (3) | −1.27974% (3) | −0.82894% (3) | −0.71409% (3) |
| uniform-many-full-edge | 3 | −1.10879% (1) | −1.29657% (1) | −1.01408% (2) | −1.29378% (1) | −1.27693% (1) |
| uniform-many-mixed-tight | 3 | −0.82776% (2) | −0.73256% (2) | −0.86606% (3) | −0.38072% (3) | −0.61014% (3) |
| uniform-none-mixed-edge | 3 | −0.25711% (3) | −0.01235% (3) | +0.36213% (3) | +1.35794% (3) | +1.29468% (3) |
| uniform-none-wide-edge | 3 | −1.31565% (2) | +0.88351% (3) | +1.24928% (3) | +0.74013% (3) | +0.68286% (3) |

## Decision

Promote to Experiment 74. On `block-chains-pinned-mid`, `pinned_chains()` is
false (ratio 0.61–0.62 < 0.80), so `build_lists_pos` (`raw`) actually ran on
it and flipped it from −2.67615% in Experiment 72 to +0.63986% (3/3 wins).
The Experiment 72 drop came from calling $O(n)$ `block_valid` early and
cutting Stage 1 to 65%. Pure SA `sa_lraw` won on all 8 families where
`build_lists_pos` ran (+1.32% mean, beating 30 s v63 on 10 of those 24
cases) with zero loss on `all_full` (+0.01% across 12 cases). Gating late
`BucketVlsn` to `pins > 0` separates where VLSN helps (`none-mixed` +0.95%,
`local-pinned` +0.58%, `chains-pin10` +0.40%, `many-mixed` +0.26%,
`layers-pinned` +0.03%) from where zero-pin pure `sa_lraw` wins (`none-wide`
+2.78% vs +2.21%, `corr-pairs` +0.86% vs +0.77%). Experiment 74 unlocks
`build_lists_pos` on all 48 cases and gates late `BucketVlsn` to `pins > 0`
with an 80–85% Stage 1 share.
