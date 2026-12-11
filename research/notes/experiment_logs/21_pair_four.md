# 21_pair_four

**Question:** Does the best solver with pair windows of 4 pass the standard check and the confirm pass?
**Setup:** `experiments/21_pair_four/main.cpp` is the best solver with the pair-window move, with windows of 4 and one such move in 1000, it orders the agents of the 180 dev instances at 4.3 s, and the organizers' scorer gives the points.
**Test:** the solver, two values: the best solver and the one with pair windows.
**Runs:** `bash experiments/21_pair_four/run.sh`
**Answer:** The standard check passes, but the confirm pass is at the bar and not clearly above it: +0.009 ± 0.004 points for each instance against the stored run of the best solver (2.1 standard errors) and +0.006 ± 0.003 against a new run of it (1.7), with all orders valid and the longest run at 4.340 s.

## Results

| solver | mean points | difference to the stored run of the best solver | difference to the new run of the best solver |
|:--|--:|--:|--:|
| best solver, stored run | 32.3121 | | |
| best solver, new run | 32.3152 | +0.0032 ± 0.0042 | |
| pair windows of 4, one move in 1000 | 32.3210 | +0.0089 ± 0.0043 | +0.0057 ± 0.0034 |
