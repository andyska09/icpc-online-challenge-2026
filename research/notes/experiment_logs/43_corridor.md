# 43_corridor

**Question:** Does a last step that finds the best order among all orders in which each agent moves at most d places add points?
**Setup:** `experiments/43_corridor/main.cpp` is the best solver with this step at the end of its search, it orders the agents of 36 instances with position intervals of six widths around a valid order, of the 174 instances of the family `plain` and of the dev instances with at least 200 agents at 2 s, and the organizers' scorer gives the points.
**Test:** the largest move d of an agent in the step, three values, and when the step runs, two values: at the end, or also twice before the end.
**Runs:** `bash experiments/43_corridor/run.sh`
**Answer:** No: no variant gains on all three sets, the best, d = 5 at the end, gives +0.018 ± 0.017 points for each instance on the width set, -0.017 ± 0.012 on `plain` and +0.001 ± 0.006 on dev, because the step itself adds only 0.01 % to 0.09 % to the points and finds nothing in most end steps with full intervals, while its time slice costs the search more (d = 7 with 0.8 s: -0.107 ± 0.017 on `plain`), but at 4.3 s d = 7 gives the proven best order on all six copies of width 5 and lowers the loss at width 10 and N = 500 from 0.61 % to 0.40 % (0.24 % with a slice of 0.25 s).

## Results

| variant, against the mean of two runs without the step | difference on the width set | difference on `plain` | difference on dev |
|:--|--:|--:|--:|
| d = 5 at the end, slice 0.15 s | +0.018 ± 0.017 | -0.017 ± 0.012 | +0.001 ± 0.006 |
| d = 6 at the end, slice 0.3 s | -0.001 ± 0.018 | -0.029 ± 0.011 | -0.007 ± 0.005 |
| d = 7 at the end, slice 0.8 s | -0.003 ± 0.025 | -0.107 ± 0.017 | -0.043 ± 0.010 |
| d = 5 at 60 %, 80 % and the end, slice 0.15 s | -0.029 ± 0.028 | -0.032 ± 0.012 | -0.003 ± 0.006 |
| extra: d = 7 at the end, slice 0.25 s | +0.020 ± 0.023 | -0.033 ± 0.013 | -0.001 ± 0.006 |
