# 29_guided_cross

**Question:** Does the exchange of two agents across the order add points when a neighbour list picks the target and the move takes the best of all near places?
**Setup:** `experiments/29_guided_cross/main.cpp` is the best solver with this move, `tools/check_moves.cpp` checks its parts against a full recomputation, the solver orders the agents of the 174 instances of the family `plain` and of the dev instances with at least 200 agents at 2 s, and the organizers' scorer gives the points.
**Test:** how often the move runs and how far a new place can be from the target, six variants.
**Runs:** `bash experiments/29_guided_cross/run.sh`
**Answer:** Yes in the screen: one such move in 300 with places up to 3 away gives +0.046 ± 0.015 points for each instance on the `plain` instances and +0.018 ± 0.007 on the dev instances, with +0.12 on pinned agents and on mixed intervals and +0.16 on local precedence, and each of the five variants is above zero on both sets.

## Results

| variant | difference on the `plain` instances | difference on the dev instances |
|:--|--:|--:|
| one move in 100, places up to 3 away | +0.053 ± 0.022 | +0.005 ± 0.006 |
| one move in 300, places up to 3 away | +0.046 ± 0.015 | +0.018 ± 0.007 |
| one move in 1000, places up to 3 away | +0.017 ± 0.016 | +0.009 ± 0.005 |
| one move in 300, places up to 5 away | +0.031 ± 0.016 | +0.004 ± 0.006 |
| one move in 300, places up to 1 away | +0.035 ± 0.017 | +0.017 ± 0.005 |
