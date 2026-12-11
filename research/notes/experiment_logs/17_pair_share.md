# 17_pair_share

**Question:** Does the pair-window move add points to the best solver when its share of the time adapts, like the share of the chains?
**Setup:** `experiments/17_pair_share/main.cpp` is the best solver with the pair-window move, and the shares of the time for chains and for pair windows follow which kind of move finds the new best orders, it orders the 108 dev instances with N >= 200 at 2 s, and the organizers' scorer gives the points.
**Test:** the pair-window move, three variants: off, and two sizes of the windows.
**Runs:** `bash experiments/17_pair_share/run.sh`
**Answer:** No: with the share that adapts, windows of 4 give +0.005 ± 0.007 points for each instance and windows of 3 give +0.003 ± 0.008, still with +0.05 to +0.07 on mixed intervals and -0.01 to -0.02 on full intervals.
**Judge:** 898.003 on the 25 preliminary tests, 2026-12-11

## Results

| pair windows | gain | cost | risk | mixed | all | all minus off ± standard error |
|:--|--:|--:|--:|--:|--:|--:|
| off | 35.142 | 32.291 | 29.845 | 26.490 | 30.942 | |
| windows of 3 | 35.147 | 32.300 | 29.846 | 26.486 | 30.945 | +0.003 ± 0.008 |
| windows of 4 | 35.148 | 32.302 | 29.847 | 26.489 | 30.946 | +0.005 ± 0.007 |
