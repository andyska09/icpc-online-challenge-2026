# 31_best_cross

**Question:** Does the guided exchange of two agents across the order add points to the new best solver, which has pair windows?
**Setup:** `experiments/31_best_cross/main.cpp` is the best solver with this move, it orders the agents of the 174 instances of the family `plain` and of the dev instances with at least 200 agents at 2 s, and the organizers' scorer gives the points.
**Test:** how often the move runs, how far a new place can be from the target, and pair windows on or off, seven variants.
**Runs:** `bash experiments/31_best_cross/run.sh`
**Answer:** No: on the new best solver each variant gives -0.002 to +0.027 points for each instance on the `plain` instances (standard error 0.015) and -0.010 to -0.016 on the dev instances (standard error 0.008), and the move without pair windows gives the same as pair windows without the move.

## Results

| variant | difference on the `plain` instances | difference on the dev instances |
|:--|--:|--:|
| one move in 300, places up to 3 away | +0.017 ± 0.014 | -0.010 ± 0.009 |
| one move in 300, places up to 1 away | +0.027 ± 0.014 | -0.012 ± 0.007 |
| one move in 100, places up to 3 away | -0.002 ± 0.016 | -0.016 ± 0.009 |
| one move in 1000, places up to 3 away | +0.013 ± 0.017 | -0.013 ± 0.009 |
| one move in 300, places up to 3 away, no pair windows | +0.006 ± 0.016 | -0.010 ± 0.007 |
| one move in 100, places up to 3 away, no pair windows | +0.013 ± 0.016 | -0.011 ± 0.008 |
