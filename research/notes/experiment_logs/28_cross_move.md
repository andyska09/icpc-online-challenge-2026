# 28_cross_move

**Question:** Does a move that exchanges two agents, where each one takes a place near the old place of the other, add points?
**Setup:** `experiments/28_cross_move/main.cpp` is the best solver with this move, `tools/check_moves.cpp` checks the move against a full recomputation, the solver orders the agents of the 174 instances of the family `plain` and of the dev instances with at least 200 agents at 2 s, and the organizers' scorer gives the points.
**Test:** the share of the new move among the plain moves, how far a new place can be from the old place of the other agent, and how far the two agents can be apart, seven variants.
**Runs:** `bash experiments/28_cross_move/run.sh`
**Answer:** No: the move passes its check (443,000 tried moves, none wrong), but each variant gives -0.008 to -0.031 points for each instance on the `plain` instances (standard error 0.015) and -0.001 to +0.012 on the dev instances (standard error 0.007), with -0.24 ± 0.10 on chain precedence and -0.06 ± 0.05 on pinned agents for a share of 10 %.

## Results

| variant | difference on the `plain` instances | difference on the dev instances |
|:--|--:|--:|
| share 5 %, places up to 3 away | -0.008 ± 0.015 | +0.010 ± 0.007 |
| share 10 %, places up to 3 away | -0.031 ± 0.015 | +0.001 ± 0.006 |
| share 20 %, places up to 3 away | -0.027 ± 0.015 | -0.001 ± 0.007 |
| share 10 %, places up to 1 away | -0.019 ± 0.017 | +0.012 ± 0.007 |
| share 10 %, places up to 6 away | -0.018 ± 0.015 | +0.002 ± 0.007 |
| share 10 %, places up to 3 away, agents at most 16 apart | -0.017 ± 0.015 | +0.009 ± 0.007 |
