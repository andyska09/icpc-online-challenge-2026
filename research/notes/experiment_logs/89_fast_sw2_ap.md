# 89_fast_sw2_ap

**Question:** Does stacking the Wave 4 `chain2` speedup (`f2fav`), length-2 in-place swaps (`go_sw2`) with `lstep = 0.025`, and startup LAPJV assignment bias (`ap_init`) beat `v88`?

**Answer:** Yes, `f2fav_s2_l25` (`v89`) beats `v88` on pooled `mirror3` runs, stays positive on `hard_t23`, and stays safe on `mirror2` and `mirror`. We drop `ap_init` because it hurt `f2fav_s2_l25` by `-0.0327 ± 0.0217%` (`t = -1.51`).

## Candidates

All four variants fit under `65,536` bytes, have zero comments, and build with zero warnings under `-Dfar= -Dnear= -Dsmall=`:

- `f2fav` (`63,191` B): single-pass row-major `build_lists_pos`, `float av`, `State::esr` adjacent cache, CSR `swb_ok`, fast `sw_ok`, `any_bit`, `bk_dag_ok`, and loop-hoisted `best_mv`.
- `f2fav_s2_l25` (`64,215` B): adds length-2 in-place block swaps (`go_sw2`, gated by `sw_in_ch && !dense_dag`) and `lstep = weak_links ? 0.025 : 0.02`.
- `f2fav_ap` (`62,925` B, `lstrip`): `f2fav` plus startup `solve_ap` and `greedy_ord(gw0, 0.001)` for `n >= 8`.
- `f2fav_s2_l25_ap` (`63,877` B, `lstrip`): `f2fav_s2_l25` plus startup `solve_ap` and `greedy_ord(gw0, 0.001)` for `n >= 8`.

## Exp 89 `mirror3` Results (4.3 s cap, vs fresh `v88`)

| Candidate | Split | W/L/T | Pts diff (± SE) | Pct diff (± SE) | `t` | Total | Max time |
|---|---|---:|---:|---:|---:|---:|---:|
| `f2fav` | fresh 75 | 39/35/1 | `-0.0040 ± 0.0102` | `-0.0065 ± 0.0266%` | `-0.24` | `-0.0103%` | `4.329 s` |
| `f2fav_s2_l25` | fresh 75 | 42/32/1 | `+0.0162 ± 0.0086` | `+0.0459 ± 0.0227%` | `+2.02` | `+0.0415%` | `4.329 s` |
| `f2fav_ap` | fresh 75 | 39/36/0 | `+0.0061 ± 0.0103` | `+0.0243 ± 0.0272%` | `+0.89` | `+0.0157%` | `4.320 s` |
| `f2fav_s2_l25_ap` | fresh 75 | 41/34/0 | `+0.0085 ± 0.0112` | `+0.0251 ± 0.0308%` | `+0.81` | `+0.0219%` | `4.334 s` |
| `f2fav` | combined 100 | 47/52/1 | `-0.0115 ± 0.0086` | `-0.0244 ± 0.0218%` | `-1.12` | `-0.0293%` | `4.329 s` |
| `f2fav_s2_l25` | combined 100 | 52/47/1 | `+0.0102 ± 0.0089` | `+0.0324 ± 0.0225%` | `+1.44` | `+0.0260%` | `4.329 s` |
| `f2fav_ap` | combined 100 | 48/51/1 | `-0.0047 ± 0.0096` | `-0.0030 ± 0.0247%` | `-0.12` | `-0.0121%` | `4.322 s` |
| `f2fav_s2_l25_ap` | combined 100 | 50/49/1 | `-0.0020 ± 0.0098` | `-0.0004 ± 0.0264%` | `-0.02` | `-0.0052%` | `4.334 s` |

Direct `ap_init` head-to-head (combined 100):

- `f2fav_ap` vs `f2fav`: `55/43/2`, `+0.0067 ± 0.0084` pts, `+0.0217 ± 0.0214%`, `t = +1.01`, total `+0.0172%`.
- `f2fav_s2_l25_ap` vs `f2fav_s2_l25`: `44/55/1`, `-0.0122 ± 0.0082` pts, `-0.0327 ± 0.0217%`, `t = -1.51`, total `-0.0313%`.

## Batch Variance and Pooled `mirror3` Evidence

Stage A drew the hottest `v88` run across all 20 Wave 4 runs on the first 25 cases (mean `39.10670` vs grand mean `39.07495`). Across all 100 cases, our `v88` run averaged `39.08690` (`+0.0211 ± 0.0142%` vs the 20x/6x `v88` grand mean `39.07834`), while the earlier `w4_chain2` `v88` run averaged `39.06384` (`-0.0396 ± 0.0154%`).

Pooling `w4_chain2` and Exp 89 (200 paired runs per solver, averaged per case into 100 paired cases):

- `f2fav` vs `v88` (pooled paired): `60/100`, `+0.0282 ± 0.0171%`, `t = +1.65`.
- `f2fav_s2_l25` vs `v88` (pooled paired): `60/100`, `+0.0561 ± 0.0172%`, `t = +3.26`.
- `f2fav_s2_l25` (2x) vs 20x/6x `v88` grand mean (`39.07834`): `60/100`, `+0.0468 ± 0.0137%`, `t = +3.41`.

Per-family breakdown (`f2fav_s2_l25` 2x mean vs 20x/6x `v88` grand mean):

| Family | W/N | Pct diff (± SE) | `t` |
|---|---:|---:|---:|
| F1 | 5/8 | `+0.0124 ± 0.0772%` | `+0.16` |
| F2 | 5/8 | `+0.0234 ± 0.0356%` | `+0.66` |
| F3 | 14/32 | `+0.0077 ± 0.0191%` | `+0.40` |
| F4 | 19/24 | `+0.1072 ± 0.0300%` | `+3.57` |
| F5 | 11/16 | `+0.0873 ± 0.0389%` | `+2.24` |
| F6 | 6/12 | `+0.0148 ± 0.0185%` | `+0.80` |

## Safety Checks (vs fresh `v88`, 4.3 s cap)

Note: `mirror_bench.py` prints `fresh v74` as a fixed label even when `base` is `solver/main.cpp` (`v88`).

| Set | W/N | Pts diff (± SE) | Pct diff (± SE) | Total | Max time |
|---|---:|---:|---:|---:|---:|
| `hard_t23` | 5/8 | `+0.0464 ± 0.0893` | `+0.1649 ± 0.2577%` | `+0.1373%` | `4.329 s` |
| `mirror2` | 50/100 | `+0.0187 ± 0.0167` | `+0.0374 ± 0.0453%` | `+0.0518%` | `4.337 s` |
| `mirror` | 49/100 | `+0.0017 ± 0.0153` | `+0.0026 ± 0.0370%` | `+0.0046%` | `4.323 s` |

## Verification (`experiments/89_fast_sw2_ap/main.cpp`)

- Size: `64,215` bytes (limit `65,536`, headroom `1,321` bytes).
- `tools/check_comments.py`: `0` comments.
- `g++-14 -std=c++20 -O2 -Wall -Wextra -Werror -Dfar= -Dnear= -Dsmall= -fsyntax-only`: `0` warnings and `0` errors.
- `tools/check_solver.py`: `PASS` (`walk PASS`, `arcs PASS`, `chains PASS`, `exchange PASS`, small `1000/1000`, dev `180/180`, sanitizers `130/130`).

## Decision

Promote `f2fav_s2_l25` to `solver/main.cpp` as `v89`. Keep `f2fav_s2_l25_ap` out because `ap_init` regressed `f2fav_s2_l25`.

## Judge Result

The submitted file is commit `1767dfe`. Leading spaces were removed so the file is `61,136` LF bytes and `62,764` CRLF characters, under the `65,535` character limit on Codeforces.

Tests `#3` through `#25` and the official total score are saved in `experiments/18_judge_match/judge_89.txt`. Tests `#1` and `#2` were not included in the pasted output.

- Official final score: **904.028**
- vs `v88` (903.801): **+0.227**
- vs `v87` (903.426): **+0.602**
- vs `v86` (902.118): **+1.910**
- vs `v74` (901.383): **+2.645**
- Pasted `#3` to `#25` CPU times: `2359 ms` to `4578 ms`. Peak memory: `5 MB`.

The competition has ended. No further solver runs are planned.
