# 05_list_moves

**Question:** How many points do moves inside their valid range and moves from neighbour lists give over the plain search?
**Setup:** `experiments/05_list_moves/main.cpp` is the plain search with three additions that a setting turns on and off, each variant orders the 180 dev instances in 4.3 s, and the organizers' scorer gives the points.
**Test:** the additions that are on, five variants: none, valid range, valid range with lists at a fixed share, the same with a share that adapts, and the same without the cost penalty in the lists.
**Runs:** `bash experiments/05_list_moves/run.sh`
**Answer:** The lists give 0.11 to 0.12 more points for each instance than the plain search (share that adapts: +0.121 ± 0.028, 32.249 against 32.128), and the valid range alone gives -0.021 ± 0.011.

## Results

| additions | gain | cost | risk | mixed | all | all minus none ± standard error | runs with 0 points | longest run (s) |
|:--|--:|--:|--:|--:|--:|--:|--:|--:|
| none | 38.441 | 33.158 | 30.590 | 26.321 | 32.128 | | 0 | 4.32 |
| valid range | 38.411 | 33.138 | 30.594 | 26.281 | 32.106 | -0.021 ± 0.011 | 0 | 4.33 |
| lists at a fixed share | 38.628 | 33.192 | 30.704 | 26.414 | 32.234 | +0.107 ± 0.028 | 0 | 4.33 |
| lists with a share that adapts | 38.643 | 33.203 | 30.724 | 26.425 | 32.249 | +0.121 ± 0.028 | 0 | 4.32 |
| the same without the cost penalty | 38.632 | 33.187 | 30.697 | 26.435 | 32.238 | +0.110 ± 0.028 | 0 | 4.32 |
