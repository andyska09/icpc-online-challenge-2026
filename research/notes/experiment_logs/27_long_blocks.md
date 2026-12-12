# 27_long_blocks

**Question:** Does an exchange of two neighbouring runs of random length, drawn as a plain move, add points?
**Setup:** `experiments/27_long_blocks/main.cpp` is the best solver with this move, it orders the agents of the 174 instances of the family `plain` and of the dev instances with at least 200 agents at 2 s, and the organizers' scorer gives the points.
**Test:** the share of the new move among the plain moves, and the longest run, five variants.
**Runs:** `bash experiments/27_long_blocks/run.sh`
**Answer:** No: the best variant, a share of 25 % with runs of up to 32 agents, gives +0.006 ± 0.016 points for each instance on the `plain` instances and +0.016 ± 0.006 on the dev instances, with -0.105 ± 0.053 on the kinds with pinned agents.

## Results

| variant | difference on the `plain` instances | difference on the dev instances |
|:--|--:|--:|
| share 10 %, runs of up to 32 | -0.016 ± 0.014 | +0.010 ± 0.006 |
| share 25 %, runs of up to 32 | +0.006 ± 0.016 | +0.016 ± 0.006 |
| share 25 %, runs of up to 8 | +0.003 ± 0.014 | +0.004 ± 0.008 |
| share 50 %, runs of up to 32 | -0.004 ± 0.015 | -0.009 ± 0.008 |
