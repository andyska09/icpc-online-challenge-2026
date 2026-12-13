# 50_drag_moves

**Question:** Does a move that takes an agent past its successors and carries them along, so that each precedence pair still holds, add points on the instances with precedence?
**Setup:** `experiments/50_drag_moves/main.cpp` is the best solver with this move, which puts an agent at a new place and moves its successors between the two places, with their own successors there, to just after it in their old order (and the same backward with predecessors), it orders the agents of the `plain`, `judge_like` and dev instances, and the organizers' scorer gives the points.
**Test:** the share of the new move among the moves of one agent, three values, and the longest distance of the move, two values.
**Runs:** `bash experiments/50_drag_moves/run.sh`
**Answer:** Yes, a little: the drag to the best place in reach (share 10 %, distance 64) adds +0.025 ± 0.005 points for each instance at 4.3 s on the 465 instances with precedence of `plain`, `judge_like`, dev, holdout and `mirror` (+0.040 ± 0.015, +0.046 ± 0.019, +0.013 ± 0.004, +0.007 ± 0.004, +0.039 ± 0.018), +0.034 ± 0.017 on the 72 of `mirror2` and +0.044 ± 0.033 on its 12 instances uniform-chains-pin10-edge, while a drag to a random place loses up to -0.124 ± 0.023 at 2 s, and at the end of the best solver an instance has 13 single moves past a successor or predecessor that would gain but only 0.01 drags that gain.
**Judge:** 899.607 on the 25 preliminary tests, 2026-12-13

## Results

| share of the drag among the run moves of one agent in % | longest distance | target | time limit | instances with precedence | count | points of the best solver | difference for each instance ± standard error | drags tried in thousands for each instance | pass the test in % of tried | applied in % of tried | applied after half the time, for each instance | at the end of the best solver at 2 s, for each instance: single moves past a successor or predecessor that gain | drags that gain | moves that gain with the carried agents up to 16 places after the moved agent |
|--:|--:|:--|--:|:--|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| 0 | | | 2 s | `plain` and `judge_like`, second run of the best solver against the first | 153 | 37.590 | +0.014 ± 0.016 | | | | | 12.98 | 0.01 | 0.03 |
| 10 | 16 | random | 2 s | `plain` and `judge_like` | 153 | 37.597 | +0.004 ± 0.018 | 475 | 2.01 | 0.42 | 10.2 | | | |
| 10 | 64 | random | 2 s | `plain` and `judge_like` | 153 | 37.597 | -0.004 ± 0.016 | 587 | 1.11 | 0.17 | 2.4 | | | |
| 30 | 16 | random | 2 s | `plain` and `judge_like` | 153 | 37.597 | +0.003 ± 0.017 | 1316 | 2.15 | 0.44 | 18.4 | | | |
| 30 | 64 | random | 2 s | `plain` and `judge_like` | 153 | 37.597 | -0.041 ± 0.018 | 1382 | 1.18 | 0.19 | 6.7 | | | |
| 60 | 16 | random | 2 s | `plain` and `judge_like` | 153 | 37.597 | -0.034 ± 0.015 | 2176 | 2.24 | 0.47 | 37.4 | | | |
| 60 | 64 | random | 2 s | `plain` and `judge_like` | 153 | 37.597 | -0.124 ± 0.023 | 1947 | 1.25 | 0.20 | 4.3 | | | |
| 10 | 16 | best | 2 s | `plain` and `judge_like` | 153 | 37.597 | +0.031 ± 0.014 |  | | |  | | | |
| 10 | 64 | best | 2 s | `plain` and `judge_like` | 153 | 37.597 | +0.063 ± 0.019 | 465 | 1.75 | 1.75 | 10.3 | | | |
| 30 | 16 | best | 2 s | `plain` and `judge_like` | 153 | 37.597 | +0.036 ± 0.014 |  | | |  | | | |
| 30 | 64 | best | 2 s | `plain` and `judge_like` | 153 | 37.597 | +0.021 ± 0.019 |  | | |  | | | |
| 60 | 16 | best | 2 s | `plain` and `judge_like` | 153 | 37.597 | +0.016 ± 0.015 |  | | |  | | | |
| 60 | 64 | best | 2 s | `plain` and `judge_like` | 153 | 37.597 | -0.005 ± 0.024 |  | | |  | | | |
| 10 | 64 | best | 2 s | chains precedence, full intervals | 15 | 39.044 | +0.292 ± 0.107 | 947 | 2.03 | 2.03 | 8.6 | 22.73 | 0.00 | 0.00 |
| 10 | 64 | best | 2 s | chains precedence, pinned intervals | 15 | 45.050 | +0.075 ± 0.070 | 1067 | 1.37 | 1.37 | 17.4 | 32.27 | 0.07 | 0.07 |
| 10 | 64 | best | 2 s | layers precedence, full intervals | 15 | 38.276 | -0.031 ± 0.035 | 397 | 1.84 | 1.84 | 0.7 | 6.87 | 0.00 | 0.00 |
| 10 | 64 | best | 2 s | layers precedence, pinned intervals | 21 | 30.491 | +0.033 ± 0.036 | 339 | 1.32 | 1.32 | 0.3 | 8.33 | 0.00 | 0.05 |
| 10 | 64 | best | 2 s | local precedence, full intervals | 6 | 53.189 | +0.033 ± 0.071 | 413 | 3.39 | 3.39 | 28.3 | 6.17 | 0.00 | 0.17 |
| 10 | 64 | best | 2 s | local precedence, pinned intervals | 15 | 47.052 | +0.078 ± 0.093 | 423 | 2.17 | 2.17 | 14.6 | 10.60 | 0.00 | 0.00 |
| 10 | 64 | best | 2 s | many precedence, full intervals | 15 | 31.495 | -0.028 ± 0.022 | 667 | 1.59 | 1.59 | 0.5 | 10.67 | 0.00 | 0.07 |
| 10 | 64 | best | 2 s | many precedence, mixed intervals | 15 | 28.413 | +0.123 ± 0.045 | 409 | 1.20 | 1.20 | 51.2 | 27.00 | 0.00 | 0.00 |
| 10 | 64 | best | 2 s | pairs precedence, full intervals | 6 | 67.587 | +0.059 ± 0.071 | 63 | 8.31 | 8.31 | 0.2 | 1.00 | 0.00 | 0.00 |
| 10 | 64 | best | 2 s | pairs precedence, wide intervals | 30 | 31.582 | +0.028 ± 0.023 | 83 | 2.04 | 2.04 | 0.0 | 3.87 | 0.03 | 0.03 |
| 10 | 64 | best | 4.3 s | `plain`, mean of two runs | 72 | 38.835 | +0.040 ± 0.015 | | | | | | | |
| 10 | 64 | best | 4.3 s | `judge_like`, mean of two runs | 81 | 36.918 | +0.046 ± 0.019 | | | | | | | |
| 10 | 64 | best | 4.3 s | dev, mean of two runs | 120 | 28.819 | +0.013 ± 0.004 | | | | | | | |
| 10 | 64 | best | 4.3 s | holdout, mean of two runs | 120 | 28.401 | +0.007 ± 0.004 | | | | | | | |
| 10 | 64 | best | 4.3 s | `mirror`, mean of two runs | 72 | 37.710 | +0.039 ± 0.018 | | | | | | | |
| 10 | 64 | best | 4.3 s | `mirror2`, mean of two runs | 72 | 36.003 | +0.034 ± 0.017 | | | | | | | |
| 10 | 64 | best | 4.3 s | `plain`, `judge_like`, dev, holdout and `mirror`, mean of two runs | 465 | 33.050 | +0.025 ± 0.005 | | | | | | | |
| 10 | 64 | best | 4.3 s | `mirror2`, the 12 instances uniform-chains-pin10-edge with 400 agents, mean of six runs | 12 | 31.464 | +0.044 ± 0.033 | | | | | | | |
