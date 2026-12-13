# 52_soft_budget

**Question:** Does a search that may go over the budget for a price that adapts, in the first part of the time, add points where the budget binds?
**Setup:** `experiments/52_soft_budget/main.cpp` is the best solver whose search may take an order with a Cost above B, up to a limit, for a price that adapts to the share of orders under the budget, and gives back to the hard budget before the end, it orders the agents of the `plain`, `judge_like`, `mirror` and dev instances at 4.3 s, and the organizers' scorer gives the points.
**Test:** the share of the time with the price, three values, and the limit on the Cost, two values.
**Runs:** `bash experiments/52_soft_budget/run.sh`
**Answer:** No: the budget binds little, because at 4.3 s the final order of the best solver has a Cost of at least 0.999 B on 2.4 % of the 787 instances (9.4 % of the `exact` ones) and its search refuses a move for the budget on 9.9 % (26.8 % of the `tight` ones), the soft budget acts on 81 to 86 instances, and no variant gains: at 2 s the six variants give -0.008 to +0.007 points for each instance where they act, and the winner (half the time, a limit of 1.2 B) gives at 4.3 s +0.001 ± 0.003 on all instances and -0.001 ± 0.004 where it acts (+0.046 ± 0.039 on the 12 uniform-chains-pin10-edge instances of `mirror2`), so solver/main.cpp stays.

## Results

| time limit | share of the time with the soft budget | limit on the Cost | instances | budget kind | count | final Cost ≥ 0.999 B, soft off | moves that the budget refuses, soft off: instances / for each taken move | instances where the soft budget acts | points, soft off | difference for each instance ± standard error | difference where the soft budget acts ± standard error |
|--:|--:|--:|:--|:--|--:|--:|--:|--:|--:|--:|--:|
| 2 s | 25 % | 1.02 B | all five sets | all | 787 | | | 83 | 37.885 | -0.001 ± 0.005 | -0.004 ± 0.005 |
| 2 s | 25 % | 1.2 B | all five sets | all | 787 | | | 84 | 37.885 | -0.002 ± 0.004 | +0.002 ± 0.003 |
| 2 s | 50 % | 1.02 B | all five sets | all | 787 | | | 81 | 37.885 | -0.007 ± 0.005 | -0.002 ± 0.005 |
| 2 s | 50 % | 1.2 B | all five sets | all | 787 | | | 84 | 37.885 | -0.005 ± 0.004 | +0.007 ± 0.007 |
| 2 s | 75 % | 1.02 B | all five sets | all | 787 | | | 83 | 37.885 | -0.001 ± 0.005 | -0.000 ± 0.005 |
| 2 s | 75 % | 1.2 B | all five sets | all | 787 | | | 84 | 37.885 | +0.005 ± 0.005 | -0.008 ± 0.006 |
| 4.3 s | 50 % | 1.2 B | `plain` | all | 174 | 4.3 % | 9.8 % / 78.717 % | 17 | 47.286 | -0.000 ± 0.008 | -0.001 ± 0.018 |
| 4.3 s | 50 % | 1.2 B | `judge_like` | all | 153 | 0.0 % | 2.6 % / 0.003 % | 3 | 42.120 | -0.001 ± 0.010 | -0.017 ± 0.001 |
| 4.3 s | 50 % | 1.2 B | `mirror` | all | 100 | 0.0 % | 7.0 % / 0.014 % | 7 | 36.898 | +0.016 ± 0.016 | -0.000 ± 0.014 |
| 4.3 s | 50 % | 1.2 B | dev | all | 180 | 2.8 % | 14.4 % / 1.417 % | 29 | 32.329 | -0.001 ± 0.003 | -0.000 ± 0.007 |
| 4.3 s | 50 % | 1.2 B | holdout | all | 180 | 3.3 % | 13.3 % / 1.520 % | 30 | 31.712 | -0.001 ± 0.002 | +0.001 ± 0.001 |
| 4.3 s | 50 % | 1.2 B | `mirror2` | all | 100 | 0.0 % | 7.0 % / 0.023 % | 8 | 35.786 | +0.001 ± 0.015 | -0.033 ± 0.019 |
| 4.3 s | 50 % | 1.2 B | `mirror2`, uniform-chains-pin10-edge | edge | 12 | 0.0 % | 8.3 % / 0.002 % | 1 | 31.399 | +0.046 ± 0.039 | -0.039 |
| 4.3 s | 50 % | 1.2 B | all five sets | loose | 72 | 0.0 % | 0.0 % / 0.000 % | 0 | 54.221 | +0.010 ± 0.011 |  |
| 4.3 s | 50 % | 1.2 B | all five sets | mid | 206 | 0.0 % | 0.0 % / 0.000 % | 1 | 39.513 | -0.002 ± 0.007 | +0.000 |
| 4.3 s | 50 % | 1.2 B | all five sets | edge | 307 | 3.4 % | 9.1 % / 1.178 % | 30 | 38.182 | -0.001 ± 0.006 | -0.001 ± 0.001 |
| 4.3 s | 50 % | 1.2 B | all five sets | tight | 138 | 1.4 % | 26.8 % / 1.339 % | 41 | 31.061 | -0.002 ± 0.006 | -0.001 ± 0.009 |
| 4.3 s | 50 % | 1.2 B | all five sets | exact | 64 | 9.4 % | 20.3 % / 181.852 % | 14 | 28.708 | +0.021 ± 0.012 | +0.001 ± 0.002 |
| 4.3 s | 50 % | 1.2 B | all five sets | all | 787 | 2.4 % | 9.9 % / 14.626 % | 86 | 37.979 | +0.001 ± 0.003 | -0.001 ± 0.004 |
