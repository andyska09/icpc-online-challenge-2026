# 12_window_polish

**Question:** Does a last step that gives each window of w positions its best order add points to the best solver?
**Setup:** `experiments/12_window_polish/main.cpp` is the best solver with a last step that slides a window over the final order and gives each window the best order of its agents, by a dynamic program over the subsets of the window, it orders the 108 dev instances with N >= 200 at 2 s, and the organizers' scorer gives the points.
**Test:** the width of the window, four values, one of them without the last step.
**Runs:** `bash experiments/12_window_polish/run.sh`
**Answer:** No: the best width, 10, gives +0.005 ± 0.006 points for each instance (30.940 against 30.935), less than two standard errors, and width 6 gives -0.011 ± 0.006.

## Results

| window width | gain | cost | risk | mixed | all | all minus no last step ± standard error |
|:--|--:|--:|--:|--:|--:|--:|
| no last step | 35.118 | 32.295 | 29.844 | 26.483 | 30.935 | |
| 6 | 35.122 | 32.288 | 29.825 | 26.463 | 30.924 | -0.011 ± 0.006 |
| 8 | 35.140 | 32.286 | 29.836 | 26.489 | 30.938 | +0.003 ± 0.006 |
| 10 | 35.143 | 32.298 | 29.848 | 26.471 | 30.940 | +0.005 ± 0.006 |
