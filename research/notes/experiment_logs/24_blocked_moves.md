# 24_blocked_moves

**Question:** What stops the moves of the best solver: an interval, precedence, or the budget?
**Setup:** `experiments/24_blocked_moves/main.cpp` is the best solver with counters, it orders the agents of the 58 instances of the family `plain` with 500 agents at 2 s, and it counts how wide the valid range of each drawn run move is, what ends that range on each side, and how many tried moves go over the budget.
**Test:** the kind of the instance, 29 values.
**Runs:** `bash experiments/24_blocked_moves/run.sh`
**Answer:** The constraints, not the budget: without constraints a run move can go to each place, and with precedence or intervals it can go to 0.5 % to 30 % of the places (64 % with few precedence pairs), the range ends at precedence in 76 % to 96 % of the cases on kinds with precedence only and at an agent that cannot shift in 51 % to 95 % on kinds with intervals, and the budget stops less than 1 % of the tried moves, except where it equals the least Cost (100 %).

## Results

| kind | valid range in % of all places | ends at the end of the order in % | at an agent that cannot shift in % | at the run's own interval in % | at precedence in % | moves over the budget in % |
|:--|--:|--:|--:|--:|--:|--:|
| block-chains-pinned-mid | 3.6 | 0.2 | 25.6 | 3.2 | 71.0 | 0.0 |
| block-none-full-edge | 100.0 | 100.0 | 0.0 | 0.0 | 0.0 | 0.2 |
| corr-none-full-edge | 100.0 | 100.0 | 0.0 | 0.0 | 0.0 | 0.0 |
| corr-pairs-wide-tight | 8.3 | 6.6 | 59.9 | 24.0 | 9.4 | 0.0 |
| needle-none-full-edge | 100.0 | 100.0 | 0.0 | 0.0 | 0.0 | 0.1 |
| needle-none-full-mid | 100.0 | 100.0 | 0.0 | 0.0 | 0.0 | 0.0 |
| safe-none-full-edge | 100.0 | 100.0 | 0.0 | 0.0 | 0.0 | 0.1 |
| safe-none-full-mid | 100.0 | 100.0 | 0.0 | 0.0 | 0.0 | 0.0 |
| safe-pairs-wide-edge | 12.4 | 9.6 | 51.2 | 29.0 | 10.2 | 0.0 |
| sparse-layers-pinned-edge | 7.6 | 0.2 | 57.8 | 3.9 | 38.1 | 0.0 |
| sparse-none-full-edge | 100.0 | 100.0 | 0.0 | 0.0 | 0.0 | 0.1 |
| sparse-none-full-mid | 100.0 | 100.0 | 0.0 | 0.0 | 0.0 | 0.0 |
| uniform-chains-full-edge | 6.7 | 3.9 | 0.0 | 0.0 | 96.1 | 0.1 |
| uniform-layers-full-edge | 16.2 | 18.6 | 0.0 | 0.0 | 81.4 | 0.0 |
| uniform-layers-pinned-edge | 6.4 | 0.2 | 68.7 | 4.6 | 26.5 | 0.0 |
| uniform-local-full-edge | 29.9 | 23.8 | 0.0 | 0.0 | 76.2 | 0.1 |
| uniform-local-pinned-tight | 7.6 | 0.2 | 55.8 | 3.8 | 40.2 | 0.0 |
| uniform-many-full-edge | 6.7 | 4.1 | 0.0 | 0.0 | 95.9 | 0.0 |
| uniform-many-mixed-tight | 1.7 | 0.9 | 52.9 | 17.3 | 28.9 | 0.0 |
| uniform-none-full-edge | 100.0 | 100.0 | 0.0 | 0.0 | 0.0 | 0.0 |
| uniform-none-full-exact | 100.0 | 100.0 | 0.0 | 0.0 | 0.0 | 100.0 |
| uniform-none-full-loose | 100.0 | 100.0 | 0.0 | 0.0 | 0.0 | 0.0 |
| uniform-none-full-mid | 100.0 | 100.0 | 0.0 | 0.0 | 0.0 | 0.0 |
| uniform-none-full-tight | 100.0 | 100.0 | 0.0 | 0.0 | 0.0 | 0.6 |
| uniform-none-mixed-edge | 2.2 | 1.4 | 75.0 | 23.6 | 0.0 | 0.1 |
| uniform-none-narrow-edge | 0.5 | 0.4 | 57.5 | 42.1 | 0.0 | 0.6 |
| uniform-none-pinned-edge | 9.7 | 0.2 | 95.3 | 4.5 | 0.0 | 0.0 |
| uniform-none-wide-edge | 14.1 | 10.3 | 56.3 | 33.4 | 0.0 | 0.0 |
| uniform-pairs-full-edge | 63.7 | 56.1 | 0.0 | 0.0 | 43.9 | 0.0 |
