# 36_small_exact

**Question:** On small instances, does the best solver find the best order, and how much of each term alone does the best order give up for the other terms?
**Setup:** `experiments/36_small_exact/exact.cpp` finds the best valid order of small instances of the family `plain` by a dynamic program over the set of placed agents and the last agent, with an upper bound that proves it, and it also finds the least Cost and the best gain-and-risk term of an order that keeps the precedence and the intervals, `solver/main.cpp` orders the same instances in 4.3 s, and the organizers' scorer gives the points.
**Test:** the kind of the instance, 29 values, and the size, three values, with three instances for each.
**Runs:** `bash experiments/36_small_exact/run.sh`
**Answer:** Yes: on all 261 instances with N = 10, 15 and 20 the best solver prints the proven best order, and that order gives up 3.2 % of the points against the least Cost and 6.6 % against the best gain and risk on average, from 0 % to 5.5 % and from 1.1 % to 29 % by kind, with 29 % in gain and risk when the budget is `exact`.

## Results

| kind | instances | proven best | solver below best | largest solver loss, % | solver loss in gain / risk / Cost, % | best order gives up in Cost, % | best order gives up in gain and risk, % |
|:--|--:|--:|--:|--:|--:|--:|--:|
| `block-chains-pinned-mid` | 9 | 9 | 0 | 0 | - | 3.45 | 1.14 |
| `block-none-full-edge` | 9 | 9 | 0 | 0 | - | 2.60 | 4.77 |
| `corr-none-full-edge` | 9 | 9 | 0 | 0 | - | 3.07 | 5.84 |
| `corr-pairs-wide-tight` | 9 | 9 | 0 | 0 | - | 1.70 | 8.70 |
| `needle-none-full-edge` | 9 | 9 | 0 | 0 | - | 5.41 | 6.72 |
| `needle-none-full-mid` | 9 | 9 | 0 | 0 | - | 4.80 | 4.37 |
| `safe-none-full-edge` | 9 | 9 | 0 | 0 | - | 3.73 | 5.05 |
| `safe-none-full-mid` | 9 | 9 | 0 | 0 | - | 2.13 | 4.13 |
| `safe-pairs-wide-edge` | 9 | 9 | 0 | 0 | - | 4.08 | 8.56 |
| `sparse-layers-pinned-edge` | 9 | 9 | 0 | 0 | - | 1.00 | 6.61 |
| `sparse-none-full-edge` | 9 | 9 | 0 | 0 | - | 5.17 | 5.38 |
| `sparse-none-full-mid` | 9 | 9 | 0 | 0 | - | 4.47 | 4.09 |
| `uniform-chains-full-edge` | 9 | 9 | 0 | 0 | - | 5.21 | 8.50 |
| `uniform-layers-full-edge` | 9 | 9 | 0 | 0 | - | 2.06 | 3.82 |
| `uniform-layers-pinned-edge` | 9 | 9 | 0 | 0 | - | 1.11 | 5.38 |
| `uniform-local-full-edge` | 9 | 9 | 0 | 0 | - | 4.34 | 9.07 |
| `uniform-local-pinned-tight` | 9 | 9 | 0 | 0 | - | 2.57 | 7.26 |
| `uniform-many-full-edge` | 9 | 9 | 0 | 0 | - | 1.80 | 4.76 |
| `uniform-many-mixed-tight` | 9 | 9 | 0 | 0 | - | 0.98 | 8.04 |
| `uniform-none-full-edge` | 9 | 9 | 0 | 0 | - | 3.28 | 4.80 |
| `uniform-none-full-exact` | 9 | 9 | 0 | 0 | - | 0.00 | 29.18 |
| `uniform-none-full-loose` | 9 | 9 | 0 | 0 | - | 1.32 | 1.41 |
| `uniform-none-full-mid` | 9 | 9 | 0 | 0 | - | 3.23 | 3.45 |
| `uniform-none-full-tight` | 9 | 9 | 0 | 0 | - | 5.45 | 6.91 |
| `uniform-none-mixed-edge` | 9 | 9 | 0 | 0 | - | 2.03 | 7.56 |
| `uniform-none-narrow-edge` | 9 | 9 | 0 | 0 | - | 4.87 | 5.53 |
| `uniform-none-pinned-edge` | 9 | 9 | 0 | 0 | - | 3.64 | 6.30 |
| `uniform-none-wide-edge` | 9 | 9 | 0 | 0 | - | 5.30 | 5.52 |
| `uniform-pairs-full-edge` | 9 | 9 | 0 | 0 | - | 5.16 | 7.09 |
| all, N = 10 | 87 | 87 | 0 | 0 | - | 3.12 | 7.48 |
| all, N = 15 | 87 | 87 | 0 | 0 | - | 3.50 | 6.30 |
| all, N = 20 | 87 | 87 | 0 | 0 | - | 3.10 | 5.88 |
| all | 261 | 261 | 0 | 0 | - | 3.24 | 6.55 |
