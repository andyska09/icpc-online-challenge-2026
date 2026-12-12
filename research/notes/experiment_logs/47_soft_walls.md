# 47_soft_walls

**Question:** Does a search that may break the intervals and the precedence for a price, which rises until the end, add points on the instances with constraints?
**Setup:** `experiments/47_soft_walls/main.cpp` is the best solver whose search may put an agent outside its interval and break a precedence pair, pays a price for each break in its value and keeps the best valid order, it orders the agents of the `plain`, `judge_like`, dev, holdout and `pins` instances, and the organizers' scorer gives the points.
**Test:** the constraints that the search may break, two values, the rule of the price, two values, and the share of the time with a price, up to three values.
**Runs:** `bash experiments/47_soft_walls/run.sh`
**Answer:** A little, and only with the intervals: to break only the intervals, for a price that adapts to the share of valid orders, in the first half of the time, gives at 4.3 s +0.093 ± 0.029 points for each instance with intervals on `plain` and +0.134 ± 0.026 on `judge_like` (+0.10 to +0.39 with pinned agents and precedence, -0.08 to -0.10 with mixed intervals and no precedence), but +0.010 ± 0.006 on dev and -0.000 ± 0.005 on holdout, and it closes 11 % of the gap to a run of 30 s on the 20 `plain` instances with 500 agents, while to break the precedence too loses (-0.182 ± 0.035 at 2 s, -0.624 ± 0.089 where the precedence is the only constraint) and so does the soft search in place of the two stages on `pins` (-0.577 ± 0.110); each order is valid, the longest run takes 4.334 s, the standard check passes, and the confirm pass gives +0.004 ± 0.005 on the 180 dev instances.

## Results

| constraints that may break | rule of the price | share of the time with a price | time limit | instances | count | points of the best solver | difference for each instance ± standard error |
|:--|:--|--:|--:|:--|--:|--:|--:|
| intervals | rises with the time | 50 % | 2 s | `plain` and `judge_like` with intervals | 132 | 37.758 | +0.115 ± 0.029 |
| intervals | rises with the time | 75 % | 2 s | `plain` and `judge_like` with intervals | 132 | 37.758 | +0.107 ± 0.040 |
| intervals | rises with the time | 90 % | 2 s | `plain` and `judge_like` with intervals | 132 | 37.758 | -0.143 ± 0.050 |
| intervals | adapts to the share of valid orders | 50 % | 2 s | `plain` and `judge_like` with intervals | 132 | 37.758 | +0.138 ± 0.027 |
| intervals | adapts to the share of valid orders | 75 % | 2 s | `plain` and `judge_like` with intervals | 132 | 37.758 | +0.096 ± 0.028 |
| intervals | adapts to the share of valid orders | 90 % | 2 s | `plain` and `judge_like` with intervals | 132 | 37.758 | +0.051 ± 0.033 |
| intervals and precedence | rises with the time | 50 % | 2 s | `plain` and `judge_like` with intervals | 132 | 37.758 | -0.169 ± 0.029 |
| intervals and precedence | adapts to the share of valid orders | 50 % | 2 s | `plain` and `judge_like` with intervals | 132 | 37.758 | -0.182 ± 0.035 |
| intervals and precedence | rises with the time | 50 % | 2 s | `plain` and `judge_like` with precedence only | 57 | 41.265 | -0.610 ± 0.080 |
| intervals and precedence | adapts to the share of valid orders | 50 % | 2 s | `plain` and `judge_like` with precedence only | 57 | 41.265 | -0.624 ± 0.089 |
| intervals, also where the pins are the only constraint, in place of the two stages | adapts to the share of valid orders | 50 % | 2 s | `pins` | 90 | 54.315 | -0.577 ± 0.110 |
| intervals | adapts to the share of valid orders | 50 % | 4.3 s | `plain` with intervals | 60 | 35.538 | +0.093 ± 0.029 |
| intervals | adapts to the share of valid orders | 50 % | 4.3 s | `judge_like` with intervals | 72 | 40.029 | +0.134 ± 0.026 |
| intervals | adapts to the share of valid orders | 50 % | 4.3 s | dev with intervals | 100 | 29.985 | +0.010 ± 0.006 |
| intervals | adapts to the share of valid orders | 50 % | 4.3 s | holdout with intervals | 100 | 29.227 | -0.000 ± 0.005 |
| intervals | adapts to the share of valid orders | 50 % | 4.3 s | `plain` with intervals, 500 agents | 20 | 32.276 | +0.059 ± 0.066 |
| none: the best solver |  |  | 30 s | `plain` with intervals, 500 agents | 20 | 32.276 | +0.558 ± 0.088 |
