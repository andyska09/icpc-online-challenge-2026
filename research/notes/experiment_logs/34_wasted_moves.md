# 34_wasted_moves

**Question:** Which tried moves of the best solver are wasted on the kinds with constraints?
**Setup:** `experiments/34_wasted_moves/main.cpp` is the best solver with counters, it orders the agents of the 58 instances of the family `plain` with 500 agents at 2 s, and for list moves, swaps and run moves it counts how many are drawn, get a value, pass the annealing test, and are applied.
**Test:** the kind of the instance, 29 values.
**Runs:** `bash experiments/34_wasted_moves/run.sh`
**Answer:** The list moves: on the kinds with constraints, 88 % to 99 % of the list moves that pass the annealing test are invalid, against 0 % without constraints and 0 % to 40 % for swaps, and a run move is never invalid.

## Results

| kind | list: drawn in millions | list: with a value in % | list: applied in % of drawn | list: invalid in % of those that pass the test | swap: drawn in millions | swap: with a value in % | swap: applied in % of drawn | swap: invalid in % of those that pass the test | run: drawn in millions | run: with a value in % | run: applied in % of drawn | run: invalid in % of those that pass the test |
|:--|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| block-chains-pinned-mid | 3.7 | 65 | 0.1 | 99 | 9.2 | 93 | 0.5 | 40 | 21.6 | 95 | 0.8 | 0 |
| block-none-full-edge | 12.0 | 59 | 2.5 | 0 | 0.8 | 100 | 7.5 | 0 | 1.8 | 100 | 8.9 | 0 |
| corr-none-full-edge | 7.9 | 57 | 2.7 | 0 | 0.6 | 100 | 6.6 | 0 | 1.3 | 100 | 9.3 | 0 |
| corr-pairs-wide-tight | 14.5 | 61 | 0.1 | 99 | 3.9 | 77 | 0.4 | 6 | 9.2 | 99 | 1.1 | 0 |
| needle-none-full-edge | 10.9 | 57 | 1.0 | 0 | 0.7 | 100 | 2.3 | 0 | 1.7 | 100 | 3.8 | 0 |
| needle-none-full-mid | 9.8 | 57 | 0.7 | 0 | 1.2 | 100 | 0.7 | 0 | 2.9 | 100 | 1.3 | 0 |
| safe-none-full-edge | 9.7 | 57 | 1.6 | 0 | 0.8 | 100 | 3.8 | 0 | 1.8 | 100 | 5.5 | 0 |
| safe-none-full-mid | 11.9 | 57 | 0.9 | 0 | 0.8 | 100 | 2.4 | 0 | 1.9 | 100 | 3.6 | 0 |
| safe-pairs-wide-edge | 3.9 | 61 | 0.5 | 95 | 5.0 | 79 | 0.5 | 5 | 11.7 | 100 | 1.0 | 0 |
| sparse-layers-pinned-edge | 4.2 | 60 | 0.2 | 98 | 5.3 | 93 | 0.9 | 16 | 12.3 | 96 | 2.0 | 0 |
| sparse-none-full-edge | 9.1 | 57 | 0.6 | 0 | 0.9 | 100 | 0.9 | 0 | 2.2 | 100 | 1.5 | 0 |
| sparse-none-full-mid | 7.4 | 57 | 1.0 | 0 | 1.2 | 100 | 0.9 | 0 | 2.7 | 100 | 1.5 | 0 |
| uniform-chains-full-edge | 4.4 | 63 | 0.2 | 99 | 7.7 | 99 | 0.8 | 31 | 17.9 | 99 | 1.8 | 0 |
| uniform-layers-full-edge | 15.8 | 60 | 0.2 | 98 | 2.6 | 100 | 1.2 | 21 | 6.0 | 100 | 2.3 | 0 |
| uniform-layers-pinned-edge | 6.4 | 61 | 0.2 | 98 | 5.0 | 92 | 0.8 | 20 | 11.6 | 94 | 1.5 | 0 |
| uniform-local-full-edge | 13.8 | 60 | 0.2 | 95 | 2.9 | 100 | 1.4 | 24 | 6.8 | 100 | 2.7 | 0 |
| uniform-local-pinned-tight | 8.1 | 62 | 0.1 | 98 | 5.2 | 91 | 1.0 | 25 | 12.1 | 95 | 2.1 | 0 |
| uniform-many-full-edge | 10.0 | 60 | 0.2 | 97 | 2.9 | 100 | 1.0 | 29 | 6.8 | 99 | 2.2 | 0 |
| uniform-many-mixed-tight | 15.0 | 60 | 0.0 | 99 | 4.7 | 72 | 0.6 | 18 | 11.0 | 89 | 1.3 | 0 |
| uniform-none-full-edge | 6.7 | 57 | 2.9 | 0 | 0.5 | 100 | 4.2 | 0 | 1.1 | 100 | 6.7 | 0 |
| uniform-none-full-exact | 8.7 | 65 | 0.0 | 0 | 2.6 | 100 | 0.0 | 0 | 6.1 | 100 | 0.0 | 0 |
| uniform-none-full-loose | 7.6 | 57 | 2.0 | 0 | 0.4 | 100 | 2.2 | 0 | 1.0 | 100 | 3.8 | 0 |
| uniform-none-full-mid | 6.2 | 57 | 2.8 | 0 | 0.4 | 100 | 3.6 | 0 | 1.0 | 100 | 5.8 | 0 |
| uniform-none-full-tight | 7.9 | 57 | 3.2 | 0 | 0.6 | 100 | 5.8 | 0 | 1.5 | 100 | 8.2 | 0 |
| uniform-none-mixed-edge | 3.6 | 62 | 0.1 | 99 | 7.6 | 69 | 0.8 | 0 | 17.8 | 88 | 1.7 | 0 |
| uniform-none-narrow-edge | 11.3 | 53 | 0.2 | 96 | 11.7 | 54 | 0.5 | 0 | 27.3 | 75 | 0.9 | 0 |
| uniform-none-pinned-edge | 7.9 | 59 | 0.3 | 88 | 2.1 | 93 | 3.1 | 0 | 5.0 | 95 | 5.5 | 0 |
| uniform-none-wide-edge | 13.1 | 60 | 0.3 | 96 | 2.5 | 78 | 1.5 | 0 | 5.7 | 100 | 3.1 | 0 |
| uniform-pairs-full-edge | 12.3 | 58 | 0.6 | 65 | 0.9 | 100 | 3.1 | 12 | 2.2 | 100 | 5.1 | 0 |
