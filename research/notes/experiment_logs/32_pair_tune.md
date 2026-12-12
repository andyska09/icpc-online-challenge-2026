# 32_pair_tune

**Question:** Do other values for the pair windows of the best solver add points: how often the move runs, and the size of a window?
**Setup:** `solver/main.cpp` orders the agents of the 174 instances of the family `plain` and of the dev instances with at least 200 agents at 2 s, and the organizers' scorer gives the points.
**Test:** how often the pair-window move runs and the size of a window, seven variants.
**Runs:** `bash experiments/32_pair_tune/run.sh`
**Answer:** No: the values of the best solver stay (one move in 1000, windows of 4), because no other variant is above it on both sets, and without pair windows the solver loses 0.031 ± 0.016 points for each instance on the `plain` instances and 0.017 ± 0.008 on the dev instances.

## Results

| variant | difference on the `plain` instances | difference on the dev instances |
|:--|--:|--:|
| no pair windows | -0.031 ± 0.016 | -0.017 ± 0.008 |
| one move in 300, windows of 4 | -0.003 ± 0.016 | -0.009 ± 0.007 |
| one move in 500, windows of 4 | +0.007 ± 0.013 | -0.009 ± 0.006 |
| one move in 2000, windows of 4 | -0.001 ± 0.016 | -0.005 ± 0.007 |
| one move in 300, windows of 3 | +0.021 ± 0.016 | -0.002 ± 0.007 |
| one move in 1000, windows of 3 | +0.021 ± 0.014 | -0.005 ± 0.006 |
