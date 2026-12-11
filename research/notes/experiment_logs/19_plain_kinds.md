# 19_plain_kinds

**Question:** Which kinds of instances show the judge's points and gains when no term is made smaller?
**Setup:** `tools/gen.py` writes instances of the new family `plain`, which keeps the full spread of gain, risk and cost, the solver that got 891.239 from the judge and the best solver order their agents at their time limit, the best solver also at 30 s, and the organizers' scorer gives the points.
**Test:** the kind of the instance (shape of S and R, precedence, intervals, budget), 29 values, and the size, three values, with two instances for each.
**Runs:** `bash experiments/19_plain_kinds/run.sh`
**Answer:** No kind alone: the kinds without constraints show the judge's gains (+0.3 % at 150 agents, +0.9 % at 300, +1.3 % at 500) but have 70 to 90 points, against 25 to 48 for the judge, and the kinds with the judge's points have a tight budget or constraints, with gains from -0.7 % to +1.7 % at 500 agents, and a run of 30 s adds +1.0 % to +2.9 % to the ones with precedence or pinned agents.

## Results

| kind | points at 150 | points at 300 | points at 500 | gain in % at 150 | gain in % at 300 | gain in % at 500 | long run in % at 150 | long run in % at 300 | long run in % at 500 |
|:--|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| block-chains-pinned-mid | 46.7 | 48.4 | 36.0 | +0.13 | +0.87 | +0.44 | +0.36 | +1.69 | +2.63 |
| block-none-full-edge | 57.4 | 57.5 | 55.3 | -0.04 | +0.17 | -0.05 | +0.20 | +0.14 | +0.58 |
| corr-none-full-edge | 65.0 | 50.7 | 45.4 | +0.15 | +0.10 | +0.33 | +0.05 | +0.15 | +0.14 |
| corr-pairs-wide-tight | 37.7 | 29.5 | 25.8 | +0.08 | +0.05 | -0.04 | +0.14 | +0.21 | +0.79 |
| needle-none-full-edge | 56.7 | 47.8 | 45.7 | +0.34 | +0.16 | +0.52 | +0.18 | +0.24 | +0.28 |
| needle-none-full-mid | 63.0 | 55.8 | 49.4 | +0.49 | +0.55 | +0.65 | -0.10 | +0.18 | +0.45 |
| safe-none-full-edge | 64.0 | 52.3 | 45.5 | +0.19 | +0.18 | +0.28 | +0.03 | +0.18 | +0.26 |
| safe-none-full-mid | 68.4 | 58.8 | 50.5 | +0.11 | +0.17 | +0.27 | +0.04 | +0.23 | +0.20 |
| safe-pairs-wide-edge | 40.5 | 32.3 | 25.7 | -0.21 | +0.30 | -0.44 | +0.75 | +0.39 | +1.71 |
| sparse-layers-pinned-edge | 21.9 | 16.0 | 9.6 | +1.84 | +8.65 | +3.10 | +0.21 | +0.99 | +1.72 |
| sparse-none-full-edge | 50.4 | 36.3 | 26.6 | +0.52 | +0.32 | +0.19 | -0.02 | +0.17 | +0.72 |
| sparse-none-full-mid | 52.2 | 38.6 | 29.8 | +0.37 | +0.34 | +0.80 | +0.24 | -0.01 | +0.83 |
| uniform-chains-full-edge | 42.7 | 37.3 | 38.6 | +0.15 | +0.02 | +1.07 | -0.09 | +1.12 | +1.02 |
| uniform-layers-full-edge | 40.0 | 38.4 | 38.5 | +0.00 | -0.05 | +0.29 | +0.29 | +1.20 | +1.20 |
| uniform-layers-pinned-edge | 36.9 | 36.9 | 35.3 | -0.17 | -0.72 | +0.48 | +0.41 | +1.33 | +2.04 |
| uniform-local-full-edge | 52.1 | 53.8 | 53.7 | -0.12 | +0.35 | +0.64 | +0.34 | +0.75 | +1.63 |
| uniform-local-pinned-tight | 43.8 | 46.4 | 46.7 | -0.08 | +0.39 | +1.67 | +0.67 | +0.98 | +2.85 |
| uniform-many-full-edge | 32.5 | 31.6 | 30.7 | -0.00 | -0.48 | -0.11 | +0.01 | +0.69 | +1.23 |
| uniform-many-mixed-tight | 28.7 | 28.3 | 28.2 | -0.02 | -0.67 | -0.29 | +0.18 | +1.17 | +1.72 |
| uniform-none-full-edge | 70.6 | 69.8 | 74.4 | +0.34 | +0.92 | +1.23 | +0.08 | +0.21 | +0.16 |
| uniform-none-full-exact | 17.1 | 14.9 | 13.4 | +0.00 | +0.00 | +0.00 | +0.00 | +0.00 | +0.00 |
| uniform-none-full-loose | 89.7 | 89.6 | 89.2 | +0.32 | +0.89 | +1.34 | +0.09 | +0.26 | +0.24 |
| uniform-none-full-mid | 79.7 | 79.9 | 78.9 | +0.30 | +0.88 | +1.41 | +0.08 | +0.14 | +0.32 |
| uniform-none-full-tight | 53.1 | 51.0 | 49.2 | +0.23 | +0.58 | +0.98 | +0.14 | -0.09 | +0.45 |
| uniform-none-mixed-edge | 59.0 | 50.0 | 46.4 | +0.49 | +0.53 | -0.66 | +0.45 | +0.19 | +2.44 |
| uniform-none-narrow-edge | 26.5 | 23.6 | 21.2 | +0.01 | +0.09 | -0.04 | -0.00 | -0.03 | +0.11 |
| uniform-none-pinned-edge | 70.3 | 67.1 | 64.1 | +0.41 | -0.35 | +0.07 | +0.13 | +1.26 | +2.28 |
| uniform-none-wide-edge | 44.7 | 45.6 | 46.6 | +0.14 | +0.50 | +1.21 | +0.45 | +0.93 | +0.61 |
| uniform-pairs-full-edge | 67.6 | 67.0 | 68.1 | +0.09 | +0.53 | +1.02 | +0.54 | +0.45 | +0.47 |
