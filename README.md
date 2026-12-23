# ICPC 2026 Online Challenge 2 — Multi-Agent Collaboration Routing - Autoresearch experiment

This project was a test of current (December 2026) coding agents capabilities on a difficult problem. I was surprised it was able to reach rank 1756. out of 7341. 

At the start I used Fable and Astra to do initial research and implementation and debugged with the rules in CLAUDE.md and other files. Claude seemed to be lost and not really motivated to win (experiment, research). Astra was better in that it critically assessed the codebase and found interesting research paths (but I did not have enough tokens to utilize its full potential). However in the last stretch Gemini Neon surprised me with its will to push forward and willingness to try new things. Also the UX of communicating its results with me was better. It kept going until the end - scores of my submissions are in [solver/README.md](solver/README.md).

Overall this was a fun little side project. 

## Agents used:

- Fable 5.2 xhigh, Opus 5.5 xhigh
- Codex Astra 6.3 xhigh
- Gemini Neon extra high orchestrator with antigravity harness

This repository holds our solver, experiments, benchmarks, and notes for the ICPC 2026 Online Challenge 2 powered by Huawei ([Codeforces 2291A](https://codeforces.com/contest/2291/problem/A)). The final submission is a single C++20 file at [solver/main.cpp](solver/main.cpp)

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

Over 89 experiments, we built and tuned a fast hybrid metaheuristic:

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
