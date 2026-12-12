# 38_hop_moves

**Question:** Does a move that puts one agent across agents that cannot shift, where these stay in place and the next agent jumps over them, add points?
**Setup:** `experiments/38_hop_moves/main.cpp` is the best solver with this move as a share of its plain moves of one agent, it orders the agents of the 174 instances of the family `plain` and of the dev instances with at least 200 agents at 2 s, and the organizers' scorer gives the points.
**Test:** the share of the new move, three values, and which agents stay in place, two values: pinned agents only, or each agent that cannot make its shift.
**Runs:** `bash experiments/38_hop_moves/run.sh`
**Answer:** No: no variant is above share 0 by two standard errors on both sets, the best (target next to a list neighbour, share 60 %) gives +0.014 ± 0.015 points for each instance on `plain` and +0.015 ± 0.006 on dev, its gain with pinned agents (+0.068 ± 0.021 in three more runs at 2 s) leaves +0.004 ± 0.003 on all 180 dev instances at 4.3 s, and no hop passes the annealing test after 40 % of the search.

## Results

| variant, against two runs with share 0 | difference on the `plain` instances | difference on the dev instances |
|:--|--:|--:|
| pinned agents stay, share 10 % | +0.025 ± 0.013 | +0.001 ± 0.005 |
| pinned agents stay, share 30 % | +0.020 ± 0.013 | +0.003 ± 0.007 |
| pinned agents stay, share 60 % | +0.017 ± 0.014 | +0.009 ± 0.005 |
| each agent that cannot shift stays, share 10 % | +0.012 ± 0.015 | +0.005 ± 0.006 |
| each agent that cannot shift stays, share 30 % | +0.014 ± 0.012 | +0.011 ± 0.005 |
| each agent that cannot shift stays, share 60 % | +0.003 ± 0.013 | +0.014 ± 0.005 |
| extra: as above, target next to a list neighbour, share 30 % | +0.020 ± 0.014 | +0.011 ± 0.006 |
| extra: as above, target next to a list neighbour, share 60 % | +0.014 ± 0.015 | +0.015 ± 0.006 |
