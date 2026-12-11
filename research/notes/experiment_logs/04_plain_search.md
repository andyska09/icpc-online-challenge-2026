# 04_plain_search

**Question:** How close to the bound does a plain search get, and where does it lose?
**Setup:** `experiments/04_plain_search/main.cpp` starts from the first valid order and runs simulated annealing with three moves (move one agent, swap two agents, move a run of 2 or 3 agents) on the 180 dev instances, and the organizers' scorer gives the points.
**Test:** the time limit of the search, four values, and the family, four values.
**Runs:** `bash experiments/04_plain_search/run.sh`
**Answer:** At 4 s the search gets 32.12 points on average, 9.82 points (1.41 times) under the bound, at about 50 million tried moves per second for every N, and it loses most on the constrained gain variants (gaps of 27 to 43 points, where the bound ignores the constraints) and on gain-only instances without constraints, where the best order of CP-SAT and LKH-3 beats it on all 20 instances with N ≥ 50, by 0.24 points at N = 50 up to 0.88 points at N = 500.

## Results

| family | mean bound | points at 0.5 s | points at 1 s | points at 2 s | points at 4 s | gap to the bound at 4 s |
|:--|--:|--:|--:|--:|--:|--:|
| gain | 53.78 | 38.20 | 38.28 | 38.34 | 38.43 | 15.35 (1.65 times) |
| cost | 44.05 | 33.06 | 33.09 | 33.12 | 33.15 | 10.90 (1.44 times) |
| risk | 35.54 | 30.41 | 30.46 | 30.54 | 30.58 | 4.96 (1.20 times) |
| mixed | 34.38 | 26.18 | 26.22 | 26.29 | 26.32 | 8.06 (1.34 times) |
| all | 41.94 | 31.96 | 32.01 | 32.07 | 32.12 | 9.82 (1.41 times) |
