# 40_reach_lists

**Question:** Do neighbour lists that hold only the neighbours that one move of one agent can reach in the current order add points?
**Setup:** `experiments/40_reach_lists/main.cpp` is the best solver whose neighbour lists leave out each neighbour that no valid move of one agent can put next to the agent in the current order, it orders the agents of the 174 instances of the family `plain` and of the dev instances with at least 200 agents at 2 s, and the organizers' scorer gives the points.
**Test:** how often the lists are built again, three values, and the size of a list, two values.
**Runs:** `bash experiments/40_reach_lists/run.sh`
**Answer:** No: against the mean of two runs with the lists of now, no variant is above by two standard errors on either set, the reachable lists built every 2 % give -0.014 ± 0.018 points for each instance on `plain` and -0.005 ± 0.009 on dev, because they gain +0.088 ± 0.024 on the instances with precedence and full intervals but lose -0.117 ± 0.033 on those with pinned or mixed intervals, and more builds lose more, because one build costs about 2.5 to 5 ms at 500 agents.

## Results

| variant, against the mean of two runs with the lists of now | difference on the `plain` instances | difference on the dev instances |
|:--|--:|--:|
| lists of now, second run against the first | +0.018 ± 0.015 | +0.003 ± 0.007 |
| reachable, built every 2 %, size 8 | -0.014 ± 0.018 | -0.005 ± 0.009 |
| reachable, built every 1 %, size 8 | -0.054 ± 0.021 | -0.012 ± 0.009 |
| reachable, built every 0.5 %, size 8 | -0.135 ± 0.040 | -0.066 ± 0.031 |
| reachable, built every 2 %, size 12 | -0.013 ± 0.018 | -0.014 ± 0.007 |
| reachable or among the best 2, built every 2 %, size 8 | +0.009 ± 0.013 | -0.009 ± 0.007 |
| extra: reachable if all agents between can shift, built every 2 %, size 8 | +0.006 ± 0.013 | +0.001 ± 0.006 |
