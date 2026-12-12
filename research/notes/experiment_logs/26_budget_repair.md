# 26_budget_repair

**Question:** Does a cost-only search with the fast moves of the solver, run before the old repair, give a valid order where the best solver fails?
**Setup:** `experiments/26_budget_repair/main.cpp` is the best solver with this search as its first repair, `tools/safety.sh` runs it on 10,000 legal instances at 0.5 s and at 4.3 s, the organizers' scorer checks each output, and the standard check and the confirm pass follow.
**Test:** the solver, two values: the best solver and the one with the new repair.
**Runs:** `bash experiments/26_budget_repair/run.sh`
**Answer:** For about half of them: with the new repair the order is invalid at 4.3 s for 10 of 14,700 hard instances, against 22 for the best solver, and at 0.5 s for 16 against 36, but 3 instances are valid only with the best solver, and the standard check passes with +0.003 ± 0.003 points for each instance in the confirm pass against a new run of the best solver.

## Results

| instances | solver | invalid at 0.5 s | invalid at 4.3 s |
|:--|:--|--:|--:|
| 10,000 standard | best solver | 7 | 6 |
| 10,000 standard | with the new repair | 4 | 3 |
| 4,700 new seeds of the classes `n500`, `locopt_tight`, `pinned` | best solver | 29 | 16 |
| 4,700 new seeds of the classes `n500`, `locopt_tight`, `pinned` | with the new repair | 12 | 7 |
