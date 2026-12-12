# 35_valid_lists

**Question:** Does a list move that is valid by design add points?
**Setup:** `experiments/35_valid_lists/main.cpp` is the best solver with a second list move, which goes through the list of an agent and takes the first neighbour that a run of 1 to 3 agents can reach inside its valid range, it orders the agents of the 174 instances of the family `plain` and of the dev instances with at least 200 agents at 2 s, and the organizers' scorer gives the points.
**Test:** the share of the new move among the list moves, four values.
**Runs:** `bash experiments/35_valid_lists/run.sh`
**Answer:** No, it loses: a share of 30 % gives -0.058 ± 0.018 points for each instance on the `plain` instances and -0.026 ± 0.010 on the dev instances, a share of 100 % gives -0.295 ± 0.054 and -0.130 ± 0.031, and the loss is largest with local precedence (-0.95), chain precedence (-0.85) and pinned agents (-0.61) at a share of 60 %.
**Judge:** 899.478 on the 25 preliminary tests, 2026-12-12

## Results

| share of the new move among the list moves | difference on the `plain` instances | difference on the dev instances |
|:--|--:|--:|
| 30 % | -0.058 ± 0.018 | -0.026 ± 0.010 |
| 60 % | -0.173 ± 0.033 | -0.080 ± 0.022 |
| 100 % | -0.295 ± 0.054 | -0.130 ± 0.031 |
