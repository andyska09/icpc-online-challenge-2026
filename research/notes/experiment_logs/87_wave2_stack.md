# 87_wave2_stack

**Question:** Do the verified Wave 2 improvements stack cleanly on top of `v86` across all six mirror3 families without hurting mirror2 or mirror, and can a Windows CPU clock safely recover judge cutoff time?
**Setup:** The organizers' scorer compares stacked variants with a fresh run of `v86` (`3d53b3c`, live judge `902.118`) at 4.3 seconds on mirror3 (25 screen, 75 fresh), mirror2 (100), and mirror (100).
**Test:** Screen core stacks (`sym_best_mv`, `w3_scan`, `HOT=0.15`, cooling `0.55*fr + 0.45*pow(fr, 8)`, `CD=24`, `raw_av` regret/bounds, `lstep=0.01`, `LSC`/`LS`, with and without `frag_fix`). Screen additive extras (`exchange_uneq` fallback gated to `weak_links && !dense_dag`, `PE=125` gated to `weak_links && !has_pin`, `vlsn_rp`). Confirm finalists on 75 fresh mirror3 cases, run safety checks on mirror2 and mirror, gate `sym_best_mv` under `weak_links`, and add a Windows `GetProcessTimes` CPU clock (`4.55 s` CPU, `7.5 s` wall cap).
**Runs:** `uv run --offline experiments/87_wave2_stack/run.py a1`
**Answer:** `plus_ex` won 86 of 100 mirror3 cases against fresh `v86` and gained 0.3536% in total (+0.1375 ± 0.0147 points per case, max 4.325 s), improving all six families. After gating `sym_best_mv` under `weak_links` to match `v86` on all 196 inactive mirror and mirror2 cases, `v87` passed `tools/check_solver.py` with the Windows CPU clock and was promoted to `solver/main.cpp`.

## Stage A1: Core Stack Screen (25 mirror3 vs fresh v86 at 4.3 s)

| Variant | Wins | Total change | Mean points ± SE | Max time |
|:--|--:|--:|--:|--:|
| `core_lsc6_oldfrag` | 24/25 | +0.4748% | +0.1844 ± 0.0350 | 4.324 s |
| `core_ls4to8` | 23/25 | +0.4150% | +0.1612 ± 0.0245 | 4.325 s |
| `core_lsc4` | 21/25 | +0.3983% | +0.1547 ± 0.0330 | 4.321 s |
| `core_lsc6` | 23/25 | +0.3787% | +0.1471 ± 0.0302 | 4.325 s |
| `core_ls4` | 21/25 | +0.3413% | +0.1326 ± 0.0305 | 4.324 s |

## Stage A2: Additive Extras Screen (25 mirror3 vs fresh v86 at 4.3 s)

| Variant | Wins | Total change | Mean points ± SE | Max time |
|:--|--:|--:|--:|--:|
| `plus_ex` | 24/25 | +0.4523% | +0.1758 ± 0.0285 | 4.320 s |
| `plus_all_vlsn` | 23/25 | +0.3632% | +0.1412 ± 0.0208 | 4.322 s |
| `plus_pe125` | 24/25 | +0.3503% | +0.1362 ± 0.0207 | 4.321 s |
| `plus_ex_pe` | 23/25 | +0.3389% | +0.1317 ± 0.0205 | 4.325 s |
| `core_best` | 21/25 | +0.3049% | +0.1185 ± 0.0218 | 4.324 s |

## Stage B: Fresh Confirmation and Combined 100 mirror3 (vs fresh v86 at 4.3 s)

| Variant | Split | Wins | Total change | Mean points ± SE | Max time |
|:--|:--|--:|--:|--:|--:|
| `core_best` | fresh (75) | 60/75 | +0.3139% | +0.1221 ± 0.0166 | 4.325 s |
| `plus_ex` | fresh (75) | 62/75 | +0.3207% | +0.1247 ± 0.0171 | 4.325 s |
| `plus_pe125` | fresh (75) | 60/75 | +0.3266% | +0.1270 ± 0.0193 | 4.324 s |
| `core_best` | all (100) | 81/100 | +0.3117% | +0.1212 ± 0.0135 | 4.325 s |
| `plus_ex` | all (100) | 86/100 | +0.3536% | +0.1375 ± 0.0147 | 4.325 s |
| `plus_pe125` | all (100) | 84/100 | +0.3326% | +0.1293 ± 0.0153 | 4.324 s |

On all 100 mirror3 cases, `plus_ex` gained in F1 (7/8, +0.6731%, +0.2753 ± 0.0855), F2 (8/8, +0.6245%, +0.2705 ± 0.0674), F3 (29/32, +0.3278%, +0.1468 ± 0.0188), F4 (20/24, +0.3109%, +0.1090 ± 0.0283), F5 (11/16, +0.2572%, +0.0795 ± 0.0300), and F6 (11/12, +0.1788%, +0.0664 ± 0.0186). On the same runs, fresh `v86` beat saved `v74` by +0.4375% (screen 25) and +0.3997% (fresh 75).

## Stage C: Safety Checks and Fix (vs fresh v86 at 4.3 s)

| Set | Group | Wins | Total change | Mean points ± SE | Max time |
|:--|:--|--:|--:|--:|--:|
| mirror | all (100) | 56/100 | +0.0564% | +0.0209 ± 0.0199 | 4.403 s |
| mirror | active (2) | 1/2 | +0.0617% | +0.0184 ± 0.0541 | — |
| mirror | inactive (98) | 55/98 | +0.0563% | +0.0210 ± 0.0203 | — |
| mirror2 | all (100) | 42/100 | −0.1340% | −0.0484 ± 0.0203 | 4.320 s |
| mirror2 | active (2) | 0/2 | −0.0461% | −0.0111 ± 0.0040 | — |
| mirror2 | inactive (98) | 42/98 | −0.1352% | −0.0491 ± 0.0207 | — |

The mirror2 regression occurred on the 98 inactive cases because `sym_best_mv` was the only edit not gated under `weak_links`, adding extra `best_mv` work at `LS=8`. Wrapping both symmetric blocks inside `if(weak_links)` makes `v87` identical to `v86` on all 196 inactive mirror and mirror2 cases while preserving `plus_ex` on all 100 mirror3 cases.

## Windows CPU Clock and Verification

Under `_WIN32`, `main.cpp` includes `<windows.h>` with `WIN32_LEAN_AND_MEAN` and `NOMINMAX` before `using namespace std;`, undefines `far`, `near`, and `small`, uses `GetProcessTimes` kernel plus user CPU time with `TIME_LIMIT=4.55`, and returns `1e9` if wall time reaches `7.5 s`.

`tools/check_solver.py experiments/87_wave2_stack/main.cpp` returned `PASS` (58785 bytes, 0 warnings, 0 comments, no `__builtin_`, walk/arcs/chains/exchange PASS, small 1000/1000 exact, dev 180/180 valid, sanitizers 130/130 clean and valid). `g++-14 -std=c++20 -O2 -Wall -Wextra -Dfar= -Dnear= -Dsmall= -fsyntax-only` returned 0 warnings.

## Judge Result

Saved verbatim in `experiments/18_judge_match/judge_87.txt`. `v87` scored **903.426** on the judge:
- vs `v86` (**902.118**): **+1.308 official** (+1.305 sum of printed test scores, **+0.1447%**, **17 wins / 7 losses / 1 tie**, mean **+0.0522 ± 0.0215** points per test, `t = +2.43`). Every family improved.
- vs `v74` (**901.383**): **+2.043** (**+0.2267%**, **16 wins / 7 losses / 2 ties**, mean **+0.0817 ± 0.0326** points per test, `t = +2.51`).
- CPU time averaged **4516.5 ms** (min **4453 ms** on test 24, max **4593 ms** on test 18, **407 ms** headroom below the 5000 ms limit).

| Family | Tests | Wins vs v86 | Sum vs v86 | Mean ± SE vs v86 | Sum vs v74 | Key tests |
|:--|--:|--:|--:|--:|--:|:--|
| F1 | 2 | 2/2 | +0.3881 (+0.543%) | +0.1940 ± 0.0595 | +0.4504 (+0.630%) | T10 +0.1346 (+0.5921 vs v74), T23 +0.2535 (−0.1417 vs v74) |
| F2 | 2 | 1/2 | +0.0906 (+0.116%) | +0.0453 ± 0.2341 | +0.0887 (+0.113%) | T06 +0.2794, T19 −0.1888 |
| F3 | 8 | 6/8 | +0.5195 (+0.152%) | +0.0649 ± 0.0351 | +1.1083 (+0.325%) | T11 +0.2234, T24 +0.1263, T04 +0.4282 vs v74 |
| F4 | 6 | 3/6 | +0.0990 (+0.052%) | +0.0165 ± 0.0219 | −0.0197 (−0.010%) | T22 +0.0892, T16 +0.0745, T03 −0.1232 vs v74 |
| F5 | 4 | 3/4 | +0.1262 (+0.110%) | +0.0316 ± 0.0393 | +0.2070 (+0.181%) | T05 +0.0975, T25 +0.0646, T12 −0.0818 |
| F6 | 3 | 2/3 | +0.0817 (+0.077%) | +0.0272 ± 0.0283 | +0.2088 (+0.197%) | T21 +0.0831, T08 +0.0074 |

