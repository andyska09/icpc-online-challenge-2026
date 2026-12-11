# 08_chains

**Question:** Does a chain of exchanges of two neighbouring runs, where each exchange removes the worst new arc of the one before, add points to the best solver?
**Setup:** `experiments/08_chains/main.cpp` is the best solver with the chain move added, it orders the agents of the 108 dev instances with N >= 200 at 2 s, and the organizers' scorer gives the points.
**Test:** the chain move, six variants: off, three depths at a fixed share of the moves, a larger fixed share, and a share that adapts.
**Runs:** `bash experiments/08_chains/run.sh`
**Answer:** Yes, with a share that adapts: +0.047 ± 0.018 points for each instance in the screen and +0.028 ± 0.009 in the confirm pass on all 180 instances at 4.3 s (32.278 against 32.250), with +0.15 to +0.51 on the instances without constraints and -0.37 on pinned intervals with local precedence, and a fixed share gives nothing on average.

## Results

| chain move | gain | cost | risk | mixed | all | all minus off ± standard error |
|:--|--:|--:|--:|--:|--:|--:|
| off | 34.970 | 32.200 | 29.703 | 26.349 | 30.806 | |
| depth 1, one move in 300 | 34.942 | 32.157 | 29.683 | 26.333 | 30.779 | -0.027 ± 0.011 |
| depth 6, one move in 300 | 34.997 | 32.136 | 29.721 | 26.356 | 30.803 | -0.003 ± 0.023 |
| depth 12, one move in 300 | 35.033 | 32.119 | 29.728 | 26.375 | 30.814 | +0.008 ± 0.024 |
| depth 12, one move in 100 | 35.004 | 32.017 | 29.695 | 26.319 | 30.759 | -0.047 ± 0.036 |
| depth 12, a share that adapts | 35.036 | 32.178 | 29.765 | 26.432 | 30.853 | +0.047 ± 0.018 |
