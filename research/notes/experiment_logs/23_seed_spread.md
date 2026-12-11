# 23_seed_spread

**Question:** For which kinds of instances do the points of the best solver differ between random seeds?
**Setup:** `experiments/23_seed_spread/main.cpp` is the best solver with a seed as an argument, it orders the agents of the 174 instances of the family `plain` at 4.3 s, and the organizers' scorer gives the points.
**Test:** the seed, five values, for each of 29 kinds and three sizes.
**Runs:** `bash experiments/23_seed_spread/run.sh`
**Answer:** For most kinds with precedence or intervals: at 500 agents the points of five seeds have a spread of 0.3 % to 0.7 % there, the best seed is 0.4 % to 0.9 % above the mean and a run of 30 s is 1.0 % to 2.6 % above it, against a spread of 0.06 % to 0.3 % on the kinds without constraints.

## Results

| kind | spread in % at 150 | spread in % at 300 | spread in % at 500 | best seed in % at 150 | best seed in % at 300 | best seed in % at 500 | long run in % at 150 | long run in % at 300 | long run i
|:--|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| block-chains-pinned-mid | +0.35 | +0.43 | +0.33 | +0.29 | +0.37 | +0.40 | +0.45 | +1.20 | +2.51 |
| block-none-full-edge | +0.08 | +0.07 | +0.15 | +0.11 | +0.10 | +0.17 | +0.19 | +0.15 | +0.36 |
| corr-none-full-edge | +0.04 | +0.04 | +0.10 | +0.06 | +0.07 | +0.11 | +0.06 | +0.09 | +0.14 |
| corr-pairs-wide-tight | +0.20 | +0.15 | +0.16 | +0.29 | +0.21 | +0.25 | +0.36 | +0.39 | +0.85 |
| needle-none-full-edge | +0.17 | +0.15 | +0.17 | +0.16 | +0.25 | +0.19 | +0.23 | +0.39 | +0.37 |
| needle-none-full-mid | +0.10 | +0.22 | +0.29 | +0.12 | +0.24 | +0.36 | +0.07 | +0.37 | +0.48 |
| safe-none-full-edge | +0.04 | +0.16 | +0.17 | +0.04 | +0.16 | +0.20 | +0.09 | +0.19 | +0.29 |
| safe-none-full-mid | +0.04 | +0.15 | +0.16 | +0.05 | +0.20 | +0.17 | +0.08 | +0.15 | +0.15 |
| safe-pairs-wide-edge | +0.34 | +0.40 | +0.50 | +0.36 | +0.29 | +0.58 | +0.46 | +0.28 | +1.14 |
| sparse-layers-pinned-edge | +0.37 | +0.41 | +0.49 | +0.42 | +0.58 | +0.69 | +0.18 | +1.29 | +2.33 |
| sparse-none-full-edge | +0.08 | +0.14 | +0.46 | +0.07 | +0.13 | +0.49 | +0.16 | +0.21 | +0.42 |
| sparse-none-full-mid | +0.26 | +0.22 | +0.27 | +0.35 | +0.30 | +0.36 | +0.48 | +0.09 | +0.55 |
| uniform-chains-full-edge | +0.27 | +0.48 | +0.50 | +0.27 | +0.53 | +0.54 | -0.04 | +1.24 | +0.97 |
| uniform-layers-full-edge | +0.25 | +0.30 | +0.49 | +0.23 | +0.30 | +0.62 | +0.24 | +1.14 | +1.21 |
| uniform-layers-pinned-edge | +0.09 | +0.43 | +0.43 | +0.12 | +0.54 | +0.60 | +0.33 | +1.07 | +2.36 |
| uniform-local-full-edge | +0.22 | +0.20 | +0.37 | +0.30 | +0.19 | +0.51 | +0.24 | +0.85 | +1.54 |
| uniform-local-pinned-tight | +0.29 | +0.46 | +0.71 | +0.25 | +0.72 | +0.86 | +0.69 | +1.12 | +2.25 |
| uniform-many-full-edge | +0.10 | +0.18 | +0.27 | +0.12 | +0.27 | +0.28 | +0.04 | +0.62 | +0.58 |
| uniform-many-mixed-tight | +0.09 | +0.36 | +0.50 | +0.10 | +0.50 | +0.69 | +0.13 | +0.40 | +1.08 |
| uniform-none-full-edge | +0.08 | +0.15 | +0.11 | +0.12 | +0.19 | +0.12 | +0.15 | +0.33 | +0.11 |
| uniform-none-full-exact | +0.00 | +0.00 | +0.00 | +0.00 | +0.00 | +0.00 | +0.00 | +0.00 | +0.00 |
| uniform-none-full-loose | +0.06 | +0.06 | +0.07 | +0.06 | +0.09 | +0.07 | +0.11 | +0.32 | +0.10 |
| uniform-none-full-mid | +0.05 | +0.06 | +0.06 | +0.06 | +0.08 | +0.07 | +0.02 | +0.11 | +0.38 |
| uniform-none-full-tight | +0.10 | +0.07 | +0.06 | +0.14 | +0.05 | +0.08 | +0.10 | -0.09 | +0.31 |
| uniform-none-mixed-edge | +0.38 | +0.54 | +0.58 | +0.52 | +0.70 | +0.67 | +0.88 | +0.82 | +1.86 |
| uniform-none-narrow-edge | +0.01 | +0.02 | +0.09 | +0.02 | +0.04 | +0.11 | +0.02 | +0.02 | +0.14 |
| uniform-none-pinned-edge | +0.25 | +0.31 | +0.56 | +0.34 | +0.46 | +0.59 | +0.27 | +1.55 | +2.61 |
| uniform-none-wide-edge | +0.30 | +0.37 | +0.52 | +0.42 | +0.40 | +0.57 | +0.57 | +0.78 | +1.34 |
| uniform-pairs-full-edge | +0.19 | +0.19 | +0.17 | +0.19 | +0.21 | +0.24 | +0.33 | +0.18 | +0.40 |
