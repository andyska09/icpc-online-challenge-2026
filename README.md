# ICPC 2026 Online Challenge 2 — Multi-Agent Collaboration Routing

This repository holds our solver, experiments, benchmarks, and notes for the ICPC 2026 Online Challenge 2 powered by Huawei ([Codeforces 2291A](https://codeforces.com/contest/2291/problem/A)). The final submission is a single C++20 file at [solver/main.cpp](solver/main.cpp) (`61,136` LF bytes, `62,764` CRLF characters, under the `65,535` character Codeforces limit).

## Judge Score Progression

On the 25 preliminary tests, our submissions climbed from `891.239` to **`904.028`**. See [solver/README.md](solver/README.md) for the full table.

- `891.239` — `05_list_moves` (`bbfdaf7`)
- `900.000` — `44_combined` (`5740976`)
- `901.383` — `74_all_pos_lists` (`19bd1ed`)
- `902.118` — `86_link_value_unified` (`3d53b3c`)
- `903.426` — `87_wave2_stack` (`f35a0cf`)
- `903.801` — `88_chain_upgrade` (`e3d48f7`)
- **`904.028`** — `89_fast_sw2_ap` / `f2fav_s2_l25` (`1767dfe`, final submission)

## What the Final Solver Does

Over 89 numbered experiments, we built and tuned a fast hybrid metaheuristic:

- **Preprocessing and start orders:** Tightens precedence and position intervals, builds feasible orders with Smith-rule sorting, repair/cheapen passes, and `greedy_ord`.
- **Fast incremental state:** Uses bitmasks, CSR adjacency arrays, and cached adjacent synergy/risk entries (`State::esr`) for fast feasibility checks and objective deltas.
- **Position-aware candidate lists:** Builds single-pass row-major candidate lists with `float` score storage, `0.52` weak-link reduced-cost discounting, raw-value regret bounds, and adaptive rebuild cadence (`lstep = 0.025` under `weak_links`).
- **Local search and SA:** Combines simulated annealing over block rotations, drags, flexible unequal-length block exchanges, and bounded ejection chains (`best_mv` and `chain_mv` with greedy 2-step continuation plus length-1 and length-2 in-place swaps).
- **Window VLSN and judge clock:** Runs exact window VLSN DP and tracks CPU time on Windows with `GetProcessTimes` (4.55 s target inside the 5.0 s limit).

## Repository Layout

- `solver/` — Final single-file solver (`main.cpp`) and judge submission history (`README.md`).
- `experiments/` — Snapshots, scripts, and raw judge logs (`18_judge_match/judge_*.txt`).
- `research/notes/experiment_logs/` — Short logs documenting each experiment, its stats, and its decision.
- `tools/` — Verification, build, comment-check, and paired benchmark utilities.
- `local_scorer.cpp` — Local scorer matching the problem formula and constraints.
- `samples/` — Problem sample instances.

## Verification and Benchmarking

- `tools/check_solver.py` checks zero compiler warnings, the byte limit, zero comments, incremental-move accuracy (`walk`, `arcs`, `chains`, `exchange`), exact small-instance scores, dev validity, and sanitizers.
- `tools/mirror_bench.py` runs paired benchmarks on our probe-calibrated local suites (`mirror`, `mirror2`, `mirror3`) to compare candidates against the live baseline before promotion.
