# 33_cycles

**Question:** Does the annealing add points when it runs in cycles, where each later cycle starts again from the best order at a lower start temperature?
**Setup:** `experiments/33_cycles/main.cpp` is the best solver with cycles, it orders the agents of the 174 instances of the family `plain` and of the dev instances with at least 200 agents at 2 s, and the organizers' scorer gives the points.
**Test:** the number of cycles and the start temperature of the later cycles, five variants.
**Runs:** `bash experiments/33_cycles/run.sh`
**Answer:** No, it loses: two cycles give -0.09 to -0.19 points for each instance on the `plain` instances and -0.04 to -0.07 on the dev instances, three cycles give -0.26 and -0.11, and the loss is largest with chain precedence (-0.63 ± 0.16) and pinned agents (-0.47 ± 0.10).

## Results

| variant | difference on the `plain` instances | difference on the dev instances |
|:--|--:|--:|
| two cycles, the second starts at 0.3 of the start temperature | -0.089 ± 0.022 | -0.039 ± 0.014 |
| two cycles, the second starts at 0.1 | -0.149 ± 0.025 | -0.061 ± 0.015 |
| two cycles, the second starts at 0.03 | -0.188 ± 0.027 | -0.073 ± 0.014 |
| three cycles, the later ones start at 0.1 | -0.256 ± 0.040 | -0.114 ± 0.024 |
