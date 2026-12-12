# 41_relax_pins

**Question:** Does a search that first lets the pinned agents take any position, then puts them back at their positions and searches again from a lower temperature, add points?
**Setup:** `experiments/41_relax_pins/main.cpp` is the best solver with this first stage on instances with pinned agents, it orders the agents of the 174 instances of the family `plain` and of the dev instances with at least 200 agents at 2 s, and the organizers' scorer gives the points.
**Test:** the share of the time for the first stage, three values, the start temperature of the second search, three values, and which agents the first stage sets free, three values: pinned agents, agents with a narrow interval too, or all agents.
**Runs:** `bash experiments/41_relax_pins/run.sh`
**Answer:** Only where the pinned agents are the only constraint: no variant is above the base on both sets, the best (pinned agents free for 50 % of the time, then a search from 0.03) gives -0.004 ± 0.036 points for each instance on `plain` and -0.035 ± 0.011 on dev, with +1.64 on pinned agents without precedence but -0.74 on mixed intervals without precedence and -0.52 on pinned agents with local precedence, and used only when the pinned agents are the only constraint it gives +0.076 ± 0.034 on `plain` and +0.004 ± 0.005 on dev, and at 4.3 s +1.56 on average on the 6 such instances (64.07 to 67.42 on one with N = 500), +0.037 ± 0.030 on all 174 `plain` instances and +0.000 ± 0.003 on all 180 dev instances.

## Results

| variant, against two runs with share 0 | difference on the `plain` instances | difference on the dev instances | difference on the instances with pinned or mixed intervals of both sets |
|:--|--:|--:|--:|
| pinned agents free, share 30 %, start 0.03 | -0.013 ± 0.040 | -0.036 ± 0.011 | -0.095 ± 0.092 |
| pinned agents free, share 50 %, start 0.03 | -0.004 ± 0.036 | -0.035 ± 0.011 | -0.054 ± 0.084 |
| pinned agents free, share 70 %, start 0.03 | -0.008 ± 0.036 | -0.033 ± 0.011 | -0.080 ± 0.083 |
| pinned agents free, share 50 %, start 0.3 | -0.024 ± 0.018 | -0.011 ± 0.009 | -0.075 ± 0.038 |
| pinned agents free, share 50 %, start 0.01 | -0.023 ± 0.038 | -0.047 ± 0.012 | -0.114 ± 0.087 |
| intervals of width 8 or less free, share 50 %, start 0.03 | +0.005 ± 0.041 | -0.061 ± 0.013 | -0.090 ± 0.093 |
| all intervals free, share 50 %, start 0.03 | -0.160 ± 0.052 | -0.131 ± 0.021 | -0.153 ± 0.094 |
| extra: pinned agents free only when they are the only constraint, share 50 %, start 0.03 | +0.076 ± 0.034 | +0.004 ± 0.005 | +0.162 ± 0.075 |
