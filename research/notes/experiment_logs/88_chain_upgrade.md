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

## Judge Result

Saved verbatim in `experiments/18_judge_match/judge_88.txt`. `v88` scored **903.801** on the judge:
- vs `v87` (**903.426**): **+0.375 official** (+0.373 sum of printed test scores, **+0.0413%**, **15 wins / 9 losses / 1 tie**, mean **+0.0149 ± 0.0176** points per test).
- vs `v74` (**901.383**): **+2.418 official** (+2.416 sum of printed test scores, **+0.2680%**, **17 wins / 7 losses / 1 tie**, mean **+0.0966 ± 0.0359** points per test, `t = +2.70`).
- CPU time averaged **4509.0 ms** (min **4453 ms**, max **4546 ms**).

| Family | Tests | Wins vs v87 | Sum vs v87 | Mean ± SE vs v87 | Sum vs v74 | Key tests |
|:--|--:|--:|--:|--:|--:|:--|
| F1 | 2 | 2/2 | +0.2957 (+0.411%) | +0.1478 ± 0.0070 | +0.7461 (+1.044%) | T10 +0.1548 (+0.7470 vs v74), T23 +0.1409 |
| F2 | 2 | 1/2 | +0.0264 (+0.034%) | +0.0132 ± 0.0939 | +0.1151 (+0.147%) | T19 +0.1071, T06 −0.0807 |
| F3 | 8 | 6/8 | +0.1134 (+0.033%) | +0.0142 ± 0.0359 | +1.2217 (+0.358%) | 8/8 vs v74; T14 +0.1455, T01 +0.0995 |
| F4 | 6 | 2/6 | −0.0813 (−0.043%) | −0.0135 ± 0.0373 | −0.1010 (−0.053%) | T03 +0.1019, T22 +0.0167, T16 −0.1788 |
| F5 | 4 | 3/4 | +0.0777 (+0.068%) | +0.0194 ± 0.0251 | +0.2847 (+0.249%) | T18 +0.0666, T25 +0.0516 |
| F6 | 3 | 1/3 | −0.0592 (−0.056%) | −0.0197 ± 0.0245 | +0.1495 (+0.141%) | 3/3 vs v74; T13 +0.0252 |
