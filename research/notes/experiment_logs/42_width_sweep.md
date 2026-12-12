# 42_width_sweep

**Question:** How do the points of the best solver change when the position intervals around a valid order grow from narrow to full, and where do they drop?
**Setup:** `experiments/42_width_sweep/widen.py` writes copies of the 6 instances `uniform-none-narrow-edge` of the family `plain` in which the interval of each agent grows around its position in the hidden order, so that each copy allows every order of the copy before it, `solver/main.cpp` orders the agents of each copy, and the organizers' scorer gives the points.
**Test:** the largest half-width of an interval, nine values, and the time limit, two values (4.3 s and 30 s).
**Runs:** `bash experiments/42_width_sweep/run.sh`
**Answer:** The points never drop: at 4.3 s they rise at each width, from 16.78 with every agent pinned to 73.22 with full intervals, but at width 10 the solver is 0.34 % below the proven best order (0.67 % at N = 500, and 0.66 % also at 30 s), and from width 20 to 160 a run of 30 s gives 0.41 % to 1.01 % more points, against 0.17 % with full intervals.

## Results

| width | points at 4.3 s | points at 30 s | gain of 30 s in % | Cost / B at 4.3 s | best points proven by the exact program | loss against the proven best at 4.3 s / 30 s in % | largest proven loss in % |
|:--|--:|--:|--:|--:|--:|--:|--:|
| 0 | 16.776 | 16.776 | +0.00 | 0.9882 | 16.776 | 0.00 / 0.00 | 0.00 |
| 2 | 18.460 | 18.460 | +0.00 | 0.9882 | 18.460 | 0.00 / 0.00 | 0.00 |
| 5 | 22.923 | 22.925 | +0.01 | 0.9863 | 22.926 | 0.01 / 0.00 | 0.00 |
| 10 | 26.551 | 26.567 | +0.06 | 0.9766 | 26.636 | 0.34 / 0.28 | 0.00 |
| 20 | 30.052 | 30.169 | +0.41 | 0.9434 |  |  | 0.00 |
| 40 | 34.028 | 34.201 | +0.55 | 0.8702 |  |  | 0.00 |
| 80 | 40.805 | 41.214 | +1.01 | 0.7273 |  |  | 0.00 |
| 160 | 49.464 | 49.929 | +0.98 | 0.5603 |  |  | 0.00 |
| full | 73.221 | 73.348 | +0.17 | 0.2119 |  |  | 0.00 |
