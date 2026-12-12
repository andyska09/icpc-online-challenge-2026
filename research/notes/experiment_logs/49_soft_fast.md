# 49_soft_fast

**Question:** Does the soft part for the intervals, used only where an instance has precedence and an interval that is not full, add points to the fast best solver on new instances?
**Setup:** `experiments/49_soft_fast/main.cpp` is the best solver with a soft part in the first half of the time, in which the search may put an agent outside its interval for a price that adapts to the share of valid orders, only on instances with precedence and an interval that is not full, it orders the agents of new instances of these kinds and of the `plain`, `judge_like`, dev and holdout instances at 4.3 s, and the organizers' scorer gives the points.
**Test:** the soft part, on or off.
**Runs:** `bash experiments/49_soft_fast/run.sh`
**Answer:** Yes, a little: at 4.3 s the soft part adds +0.031 ± 0.009 points for each instance on the 180 new instances (+0.115 ± 0.018 where agents are pinned, but -0.019 ± 0.012 with wide intervals and -0.011 ± 0.005 with narrow ones), +0.109 ± 0.030 on `plain`, +0.131 ± 0.028 on `judge_like`, +0.009 ± 0.005 on dev, +0.007 ± 0.004 on holdout, +0.085 ± 0.030 and +0.057 ± 0.039 on the two judge mirrors (-0.097 ± 0.074 on the 12 instances `uniform-chains-pin10-edge`) and +0.049 ± 0.007 on all 556 such instances, while at fixed work every other order stays the same; the standard check passes, and the confirm pass gives +0.008 ± 0.004 on the 180 dev instances, with each order valid and the longest run 4.325 s.
**Judge:** 894.304 on the 25 preliminary tests, 2026-12-13

## Results

| instances | group | count | points with the soft part off | difference for each instance ± standard error |
|:--|:--|--:|--:|--:|
| new, with precedence and intervals | all | 180 | 31.267 | +0.031 ± 0.009 |
| new, with precedence and intervals | precedence: layers | 42 | 26.582 | +0.061 ± 0.016 |
| new, with precedence and intervals | precedence: pairs | 54 | 31.031 | -0.005 ± 0.007 |
| new, with precedence and intervals | precedence: local | 36 | 29.894 | +0.041 ± 0.023 |
| new, with precedence and intervals | precedence: many | 24 | 31.820 | +0.080 ± 0.023 |
| new, with precedence and intervals | precedence: chains | 24 | 41.502 | -0.003 ± 0.034 |
| new, with precedence and intervals | intervals: mixed | 36 | 28.015 | +0.024 ± 0.016 |
| new, with precedence and intervals | intervals: wide | 60 | 33.963 | -0.019 ± 0.012 |
| new, with precedence and intervals | intervals: pinned | 54 | 34.282 | +0.115 ± 0.018 |
| new, with precedence and intervals | intervals: narrow | 30 | 24.351 | -0.011 ± 0.005 |
| new, with precedence and intervals | 150 agents | 60 | 34.979 | +0.009 ± 0.007 |
| new, with precedence and intervals | 300 agents | 60 | 31.203 | +0.045 ± 0.013 |
| new, with precedence and intervals | 500 agents | 60 | 27.619 | +0.039 ± 0.022 |
| `plain` with precedence and intervals | all | 42 | 33.461 | +0.109 ± 0.030 |
| `judge_like` with precedence and intervals | all | 54 | 37.247 | +0.131 ± 0.028 |
| dev with precedence and intervals | all | 80 | 30.014 | +0.009 ± 0.005 |
| holdout with precedence and intervals | all | 80 | 29.138 | +0.007 ± 0.004 |
| judge mirror with precedence and intervals | all | 60 | 37.085 | +0.085 ± 0.030 |
| second judge mirror with precedence and intervals | all | 60 | 34.793 | +0.057 ± 0.039 |
| second judge mirror with precedence and intervals | uniform-chains-pin10-edge | 12 | 31.543 | -0.097 ± 0.074 |
| all of these sets | all | 556 | 32.535 | +0.049 ± 0.007 |
