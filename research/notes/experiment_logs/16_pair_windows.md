# 16_pair_windows

**Question:** Does a move that gives the agents of two small windows their best places, one window at an agent and one at a partner from its list, add points to the best solver?
**Setup:** `experiments/16_pair_windows/main.cpp` is the best solver with this move inside the search (a dynamic program over the subsets of the two windows finds the best places, and all other agents stay), it orders the 108 dev instances with N >= 200 at 2 s, and the organizers' scorer gives the points.
**Test:** the move, five variants: off, two sizes of the windows, each at two shares of the moves.
**Runs:** `bash experiments/16_pair_windows/run.sh`
**Answer:** Not on average: the best variant (windows of 3, one move in 300) gives +0.013 ± 0.007 points for each instance, with +0.068 ± 0.015 on the 21 instances with mixed intervals and -0.024 ± 0.016 on the 21 with wide intervals, so no confirm pass ran.

## Results

| pair windows | gain | cost | risk | mixed | all | all minus off ± standard error |
|:--|--:|--:|--:|--:|--:|--:|
| off | 35.156 | 32.295 | 29.849 | 26.491 | 30.948 | |
| windows of 3, one move in 300 | 35.167 | 32.308 | 29.865 | 26.502 | 30.960 | +0.013 ± 0.007 |
| windows of 3, one move in 1000 | 35.142 | 32.305 | 29.858 | 26.490 | 30.949 | +0.001 ± 0.008 |
| windows of 4, one move in 1000 | 35.165 | 32.310 | 29.862 | 26.494 | 30.958 | +0.010 ± 0.009 |
| windows of 4, one move in 3000 | 35.124 | 32.308 | 29.825 | 26.482 | 30.935 | -0.013 ± 0.008 |
