# 09_narrow_exact

**Question:** How many points does the best solver lose on instances with narrow intervals, against the best order?
**Setup:** `experiments/09_narrow_exact/exact.cpp` finds the best order of the 10 dev instances with narrow intervals by a dynamic program over the positions, with an upper bound that proves it, `solver/main.cpp` orders the same instances in 4.3 s, and the organizers' scorer gives the points.
**Test:** the instance, 10 values.
**Runs:** `bash experiments/09_narrow_exact/run.sh`
**Answer:** Almost none: on the 8 instances where the bound proves the best order the solver loses at most 0.018 points (0 on 5 of them), and on the 2 instances where the budget binds it is at most 0.079 under the bound.

## Results

| instance | N | best solver | exact order | upper bound | exact order minus best solver |
|:--|--:|--:|--:|--:|--:|
| gain_uniform-local-narrow-edge | 20 | 26.0342 | 26.0342 | 26.0342 | 0.0000 |
| gain_uniform-local-narrow-edge | 100 | 21.8081 | 21.7846 | 21.8872 | -0.0235 |
| gain_uniform-local-narrow-edge | 200 | 23.8341 | 23.8424 | 23.8424 | +0.0083 |
| gain_uniform-local-narrow-edge | 350 | 19.9637 | 19.9626 | 19.9673 | -0.0011 |
| gain_uniform-local-narrow-edge | 500 | 16.2452 | 16.2490 | 16.2490 | +0.0038 |
| risk_uniform-local-narrow-loose | 20 | 47.4307 | 47.4307 | 47.4307 | 0.0000 |
| risk_uniform-local-narrow-loose | 100 | 53.1101 | 53.1101 | 53.1101 | 0.0000 |
| risk_uniform-local-narrow-loose | 200 | 50.1926 | 50.1926 | 50.1926 | 0.0000 |
| risk_uniform-local-narrow-loose | 350 | 44.0256 | 44.0256 | 44.0256 | 0.0000 |
| risk_uniform-local-narrow-loose | 500 | 40.3487 | 40.3665 | 40.3665 | +0.0177 |
