# 07_beam

**Question:** Does a beam search that builds the order from the left give more points than the plain search, and on which instances?
**Setup:** `experiments/07_beam/main.cpp` builds orders with a beam search on the full points (equal partial orders merged, the width doubles until the time ends) and then improves the best one with the search of the best solver, on the 108 dev instances with N >= 200 at 2 s, and the organizers' scorer gives the points.
**Test:** the solver, four variants: the best solver alone, the beam search alone, the beam search with a guess for the arcs of the agents that are left, and the beam search followed by the search of the best solver.
**Runs:** `bash experiments/07_beam/run.sh`
**Answer:** The beam search alone loses 1.10 ± 0.12 points for each instance (1.04 ± 0.10 with the guess) on all kinds of instances except narrow intervals, but as the start of the search it gains 0.09 ± 0.03, all of it on pinned intervals and on chain, layer and local precedence, and a beam of width 1 gives the same gain.
**Judge:** 891.239 on the 25 preliminary tests, 2026-12-11

## Results

| solver | gain | cost | risk | mixed | all | difference to the first row |
|:--|--:|--:|--:|--:|--:|--:|
| the best solver alone (`experiments/05_list_moves/main.cpp`) | 34.99 | 32.19 | 29.71 | 26.34 | 30.81 | |
| the beam search alone | 33.92 | 31.03 | 28.89 | 25.01 | 29.71 | -1.10 ± 0.12 |
| the beam search with the guess | 34.04 | 31.00 | 28.89 | 25.15 | 29.77 | -1.04 ± 0.10 |
| the beam search for 10 % of the time, then the search | 35.05 | 32.29 | 29.81 | 26.43 | 30.90 | +0.09 ± 0.03 |
