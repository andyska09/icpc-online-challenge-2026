# 25_loss_by_term

**Question:** In which term does the best solver stand far from the best value of that term alone: the cost, or gain and risk?
**Setup:** `tools/bound.cpp` gives, for each of the 174 instances of the family `plain`, the least Cost without constraints and an upper bound of the gain and risk terms without constraints, and the orders of the best solver at 4.3 s give its own values.
**Test:** the kind of the instance, 29 values, and the size, three values.
**Runs:** `bash experiments/25_loss_by_term/run.sh`
**Answer:** In both, and more in gain and risk: on the kinds without constraints the best solver is 1.1 % to 6.2 % of the points away from the least Cost and 1.1 % to 9.0 % away from the bound of gain and risk, and on the kinds with constraints the two losses are 6 % to 81 % and 5 % to 49 %, where the bound ignores the constraints and so cannot show the room.

## Results

| kind | loss in cost at 150 | loss in cost at 300 | loss in cost at 500 | loss in gain and risk at 150 | loss in gain and risk at 300 | loss in gain and risk at 500 |
|:--|--:|--:|--:|--:|--:|--:|
| block-chains-pinned-mid | 32.2 | 34.4 | 33.7 | 11.1 | 13.1 | 16.3 |
| block-none-full-edge | 2.8 | 1.6 | 1.6 | 6.3 | 1.9 | 5.1 |
| corr-none-full-edge | 1.4 | 1.4 | 1.8 | 2.7 | 3.9 | 4.5 |
| corr-pairs-wide-tight | 41.6 | 50.1 | 47.7 | 7.4 | 9.1 | 11.3 |
| needle-none-full-edge | 6.2 | 5.4 | 5.5 | 6.5 | 9.1 | 9.0 |
| needle-none-full-mid | 4.7 | 5.2 | 5.0 | 5.7 | 6.5 | 7.0 |
| safe-none-full-edge | 2.0 | 2.9 | 4.8 | 3.9 | 6.1 | 8.8 |
| safe-none-full-mid | 1.8 | 2.9 | 5.0 | 3.6 | 5.3 | 6.6 |
| safe-pairs-wide-edge | 39.7 | 43.0 | 47.5 | 11.1 | 17.2 | 25.7 |
| sparse-layers-pinned-edge | 67.9 | 65.4 | 64.1 | 27.2 | 33.1 | 43.1 |
| sparse-none-full-edge | 5.1 | 5.8 | 5.6 | 6.7 | 8.3 | 8.9 |
| sparse-none-full-mid | 5.1 | 6.0 | 5.2 | 6.1 | 7.2 | 6.6 |
| uniform-chains-full-edge | 47.2 | 50.7 | 49.3 | 15.9 | 18.0 | 19.4 |
| uniform-layers-full-edge | 56.8 | 59.0 | 58.1 | 10.1 | 11.5 | 12.4 |
| uniform-layers-pinned-edge | 57.1 | 63.4 | 62.1 | 11.3 | 13.3 | 16.2 |
| uniform-local-full-edge | 25.1 | 24.1 | 25.8 | 9.2 | 11.2 | 11.8 |
| uniform-local-pinned-tight | 37.2 | 38.6 | 35.1 | 11.4 | 13.7 | 16.9 |
| uniform-many-full-edge | 71.7 | 71.8 | 74.8 | 14.4 | 16.9 | 19.1 |
| uniform-many-mixed-tight | 81.2 | 75.4 | 73.2 | 19.9 | 22.6 | 25.4 |
| uniform-none-full-edge | 1.9 | 2.1 | 1.9 | 3.4 | 4.2 | 4.3 |
| uniform-none-full-exact | 0.0 | 0.0 | 0.0 | 70.0 | 83.4 | 94.5 |
| uniform-none-full-loose | 1.2 | 1.1 | 1.2 | 1.1 | 1.4 | 1.7 |
| uniform-none-full-mid | 1.7 | 1.7 | 1.9 | 3.4 | 3.4 | 3.9 |
| uniform-none-full-tight | 2.0 | 2.3 | 2.6 | 5.6 | 5.8 | 6.5 |
| uniform-none-mixed-edge | 19.7 | 31.9 | 31.4 | 9.4 | 13.1 | 19.5 |
| uniform-none-narrow-edge | 80.2 | 81.4 | 79.7 | 27.5 | 38.0 | 49.0 |
| uniform-none-pinned-edge | 7.3 | 6.6 | 5.8 | 4.6 | 8.2 | 12.5 |
| uniform-none-wide-edge | 43.3 | 40.1 | 39.8 | 8.6 | 10.7 | 11.2 |
| uniform-pairs-full-edge | 7.7 | 8.7 | 9.0 | 5.7 | 6.3 | 6.5 |
