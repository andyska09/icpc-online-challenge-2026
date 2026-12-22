# 88_chain_upgrade

**Question:** Do lossless `best_mv` speedups, greedy chain continuation (`ext_k=2`), gated in-place swaps inside `best_mv` (`sw_in_ch`), and removing `fragment` beat `v87` across all six mirror3 families, `hard_t23`, `mirror2`, and `mirror`?
**Setup:** The organizers' scorer compares orders with a fresh run of `v87` (`f35a0cf`, live judge `903.426`) at 4.3 seconds on mirror3 (25 screen, 75 fresh), `hard_t23` (8 cases), mirror2 (100), and mirror (100).
**Test:** Add `O(1)` `kp_pst` stamp check, early `arc_ok` guard, cached `fu`/`lv`, drop 3 duplicate `fw`/`ld` loops, add flat CSR `succ`/`pred` in `bk_ok`, extend `chain_mv` up to 2 greedy steps after `nw >= tgt`, add in-place swaps inside `best_mv` when `weak_links && (n_pin > 0 || dense_dag)`, and remove the `fragment` branch.
**Runs:** `uv run --offline experiments/88_chain_upgrade/run.py all`
**Answer:** `v88` won 73 of 100 mirror3 cases against fresh `v87` and gained 0.1847% in total (+0.0721 ± 0.0114 points per case, 6.3σ, max 4.332 s), improving all six families. It also gained +0.2308% on `hard_t23` (5/8) and stayed flat on mirror2 (−0.0401%) and mirror (−0.0010%).

## Ablation on 100 mirror3 Cases (vs fresh v87 at 4.3 s)

| Variant | Wins | Total change | Mean points ± SE | Mean % ± SE | Max time |
|:--|--:|--:|--:|--:|--:|
| `a_csr` (lossless speedups only) | 58/100 | +0.0733% | +0.0286 ± 0.0105 | +0.0691 ± 0.0271% | 4.538 s |
| `c_ext2` (`a_csr` + `ext_k=2`) | 62/100 | +0.0961% | +0.0375 ± 0.0103 | +0.0909 ± 0.0257% | 4.345 s |
| `m_ce2_swg_f32` (+ `sw_in_ch`, `frag=1/32`) | 71/100 | +0.1742% | +0.0680 ± 0.0115 | +0.1882 ± 0.0318% | 4.348 s |
| `m_ce2_swg_nf` (+ `frag=0`) | 73/100 | +0.1847% | +0.0721 ± 0.0114 | +0.1959 ± 0.0310% | 4.332 s |

On the 75 fresh mirror3 cases alone, `m_ce2_swg_nf` won **59/75** (+0.2078% total, +0.0811 ± 0.0129 points, +0.2179 ± 0.0353%, max 4.332 s). On all 100 mirror3 cases, it gained in F1 (5/8, +0.2024%, +0.0833 ± 0.0751), F2 (7/8, +0.1349%, +0.0587 ± 0.0254), F3 (23/32, +0.1200%, +0.0539 ± 0.0171), F4 (19/24, +0.3852%, +0.1354 ± 0.0249), F5 (11/16, +0.1593%, +0.0494 ± 0.0246), and F6 (8/12, +0.0684%, +0.0254 ± 0.0103).

## Supplementary and Safety Checks (vs fresh v87 at 4.3 s)

| Set | Cases | Wins | Total change | Mean points ± SE | Max time |
|:--|--:|--:|--:|--:|--:|
| `hard_t23` | 8 | 5/8 | +0.2308% | +0.0781 ± 0.0688 | 4.328 s |
| mirror2 | 100 | 46/100 | −0.0401% | −0.0145 ± 0.0267 | 4.324 s |
| mirror | 100 | 54/100 | −0.0010% | −0.0004 ± 0.0201 | 4.336 s |

`experiments/88_chain_upgrade/main.cpp` gates `sw_in_ch` under `weak_links` and deletes the dead `if(fragment)` branch (60,521 bytes, 0 comments, 0 warnings under `g++-14 -std=c++20 -O2 -Wall -Wextra -Dfar= -Dnear= -Dsmall= -fsyntax-only`).

`tools/check_solver.py experiments/88_chain_upgrade/main.cpp` returned `PASS` (60,521 bytes, 0 warnings, 0 comments, no `__builtin_`, walk/arcs/chains/exchange PASS, small 1000/1000 exact, dev 180/180 valid, sanitizers 130/130 clean and valid).
