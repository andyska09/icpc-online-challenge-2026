# 44_combined

**Question:** Does the solver with the two stages and the reachable lists, each only on its own kind of instance, add points at the full time limit?
**Setup:** `experiments/44_combined/main.cpp` is the best solver of before with two parts, the two stages if the pinned agents are the only constraint and the reachable lists if the instance has precedence and each agent has the full interval, it orders the agents of the `plain`, dev and holdout instances and of 90 new instances where the pinned agents are the only constraint, at 4.3 s, and the organizers' scorer gives the points.
**Test:** the two parts, on or off.
**Runs:** `bash experiments/44_combined/run.sh`
**Answer:** Yes, and almost all of it comes from the two stages: they give +0.940 ± 0.095 points for each instance on the 90 new instances (higher on 78 and lower on 6, +0.23 at 150 agents and +1.68 at 500, above zero for each shape and each budget) and +1.63 ± 0.60 on the 6 such `plain` instances, the reachable lists give +0.020 ± 0.006 on their 40 holdout instances, +0.002 ± 0.009 on dev and +0.052 ± 0.051 on `plain`, the points stay within ±0.011 where no part acts, each order is valid, the longest run takes 4.342 s, and the standard check passes.
**Judge:** 900.000 on the 25 preliminary tests, 2026-12-12
**Judge:** 899.312 on the 25 preliminary tests, 2026-12-12, the same solver again

## Results

| instances | count | points, both parts off | points, both parts on | difference |
|:--|--:|--:|--:|--:|
| `plain`, the two stages act | 6 | 67.345 | 68.971 | +1.626 ± 0.596 |
| `plain`, the reachable lists act | 30 | 46.222 | 46.274 | +0.052 ± 0.051 |
| `plain`, no part acts | 138 | 46.525 | 46.525 | -0.000 ± 0.011 |
| `plain`, all | 174 | 47.191 | 47.256 | +0.065 ± 0.032 |
| `dev`, the reachable lists act | 40 | 26.428 | 26.430 | +0.002 ± 0.009 |
| `dev`, no part acts | 140 | 34.004 | 34.007 | +0.003 ± 0.004 |
| `dev`, all | 180 | 32.320 | 32.323 | +0.003 ± 0.004 |
| `holdout`, the reachable lists act | 40 | 26.908 | 26.928 | +0.020 ± 0.006 |
| `holdout`, no part acts | 140 | 33.076 | 33.077 | +0.001 ± 0.004 |
| `holdout`, all | 180 | 31.706 | 31.711 | +0.005 ± 0.003 |
| `pins`, the two stages act | 90 | 53.526 | 54.467 | +0.940 ± 0.095 |
