# 18_judge_match

**Question:** Do our dev instances show the gains between two solvers that the judge's 25 tests show?
**Setup:** The solver that got 891.239 from the judge and the best solver order the agents of the 180 dev instances at their time limit, the organizers' scorer gives the points, and the judge's protocols give the points of the same two solvers on its 25 tests.
**Test:** the set of tests: two groups of the judge's tests by their memory, and our instances by size and by each part of their variant.
**Runs:** `bash experiments/18_judge_match/run.sh`
**Answer:** Only the large ones, and at lower points: ours gain +0.45 % at 350 agents and +0.83 % at 500, against +0.47 % and +1.03 % in the judge's two groups, ours with at most 100 agents gain nothing, and ours that gain above 1.5 % have 15 points on average, against 37 for the judge's four.

## Results

| tests | count | mean points | mean gain | mean gain in % | tests that gain above 1.5 % | their mean points |
|:--|--:|--:|--:|--:|--:|--:|
| judge, 0 MB | 13 | 39.25 | +0.197 | +0.47 | 0 |  |
| judge, 3 MB | 12 | 32.31 | +0.350 | +1.03 | 4 | 36.95 |
| ours, N = 10 | 12 | 41.62 | +0.000 | +0.00 | 0 |  |
| ours, N = 20 | 16 | 30.09 | +0.000 | +0.00 | 0 |  |
| ours, N = 50 | 20 | 37.09 | +0.001 | +0.00 | 0 |  |
| ours, N = 100 | 24 | 31.10 | +0.001 | +0.00 | 0 |  |
| ours, N = 200 | 32 | 33.78 | +0.040 | +0.14 | 0 |  |
| ours, N = 350 | 36 | 31.42 | +0.099 | +0.45 | 3 | 15.77 |
| ours, N = 500 | 40 | 28.38 | +0.143 | +0.83 | 6 | 14.68 |
