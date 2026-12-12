# 46_speed

**Question:** Where does the best solver spend its time on large instances with constraints, and how many points does a faster search with the same moves give?
**Setup:** `experiments/46_speed/main.cpp` is the best solver made faster without a change of its search, a profiler shows where its time goes, it orders the agents of the `plain` and `judge_like` instances at 4.3 s, and the organizers' scorer gives the points.
**Test:** the version of the solver, before and after each speed-up, with its moves per second for each kind.
**Runs:** `bash experiments/46_speed/run.sh`
**Answer:** Other moves take 42 % of the time, chain moves 33 %, pair windows 17 % and list builds 6 %, and the same search at 1.32 times the speed with 300 agents and 1.38 times with 500 gives +0.019 ± 0.013 points for each instance on `plain`, +0.044 ± 0.015 on `judge_like` and +0.009 ± 0.004 in the confirm pass, against +0.081 and +0.121 for twice the time.
**Judge:** 899.757 on the 25 preliminary tests, 2026-12-12

## Results

| kind | chain moves in % of time | pair windows in % | list builds in % | other moves in % | base: million moves per second at N = 500 | fast against base: moves per second at N = 300 | at N = 500 | fast against base: points at 4.3 s | base at 8.6 s against 4.3 s: points |
|:--|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| block-chains-pinned-mid | 7 | 8 | 6 | 77 | 9.9 | 1.18 | 1.25 | +0.042 | +0.238 |
| block-none-full-edge | 33 | 24 | 6 | 35 | 5.4 | 1.43 | 1.42 | +0.036 | +0.034 |
| corr-none-full-edge | 45 | 20 | 6 | 27 | 8.1 | 1.43 | 1.46 | +0.026 | +0.056 |
| corr-pairs-wide-tight | 9 | 19 | 5 | 65 | 8.2 | 1.21 | 1.24 | +0.045 | +0.150 |
| needle-none-full-edge | 51 | 17 | 6 | 25 | 8.2 | 1.40 | 1.45 | +0.054 | +0.038 |
| needle-none-full-mid | 42 | 23 | 6 | 27 | 8.1 | 1.40 | 1.52 | -0.009 | +0.089 |
| safe-none-full-edge | 48 | 18 | 6 | 27 | 7.8 | 1.36 | 1.45 | -0.064 | +0.027 |
| safe-none-full-mid | 48 | 19 | 6 | 25 | 7.6 | 1.41 | 1.44 | -0.005 | +0.029 |
| safe-pairs-wide-edge | 12 | 20 | 5 | 62 | 8.4 | 1.28 | 1.28 | +0.035 | +0.031 |
| sparse-layers-pinned-edge | 15 | 11 | 6 | 67 | 8.2 | 1.14 | 1.22 | -0.023 | +0.055 |
| sparse-none-full-edge | 56 | 15 | 6 | 21 | 8.4 | 1.37 | 1.46 | +0.072 | +0.046 |
| sparse-none-full-mid | 50 | 19 | 6 | 24 | 8.6 | 1.45 | 1.49 | +0.032 | +0.030 |
| uniform-chains-full-edge | 10 | 16 | 6 | 66 | 7.4 | 1.24 | 1.30 | -0.027 | +0.069 |
| uniform-layers-full-edge | 14 | 23 | 6 | 53 | 5.8 | 1.19 | 1.35 | +0.136 | +0.168 |
| uniform-layers-pinned-edge | 23 | 12 | 5 | 57 | 8.7 | 1.12 | 1.29 | -0.105 | -0.079 |
| uniform-local-full-edge | 44 | 12 | 7 | 34 | 7.4 | 1.36 | 1.37 | +0.134 | +0.161 |
| uniform-local-pinned-tight | 18 | 13 | 5 | 59 | 9.4 | 1.26 | 1.27 | +0.241 | +0.279 |
| uniform-many-full-edge | 14 | 19 | 5 | 60 | 6.9 | 1.20 | 1.30 | +0.047 | +0.040 |
| uniform-many-mixed-tight | 13 | 11 | 3 | 69 | 9.7 | 1.24 | 1.25 | +0.040 | +0.114 |
| uniform-none-full-edge | 54 | 15 | 5 | 24 | 8.0 | 1.41 | 1.43 | +0.040 | +0.027 |
| uniform-none-full-exact | 31 | 29 | 6 | 33 | 11.6 | 1.66 | 1.70 | +0.000 | +0.000 |
| uniform-none-full-loose | 57 | 16 | 5 | 20 | 7.2 | 1.39 | 1.47 | -0.001 | +0.090 |
| uniform-none-full-mid | 55 | 14 | 4 | 24 | 7.6 | 1.42 | 1.43 | +0.004 | +0.069 |
| uniform-none-full-tight | 48 | 19 | 6 | 25 | 8.0 | 1.41 | 1.40 | +0.019 | +0.027 |
| uniform-none-mixed-edge | 25 | 22 | 6 | 45 | 11.6 | 1.33 | 1.39 | +0.063 | +0.341 |
| uniform-none-narrow-edge | 7 | 10 | 2 | 79 | 13.9 | 1.18 | 1.16 | -0.000 | +0.010 |
| uniform-none-pinned-edge | 59 | 11 | 12 | 14 | 8.1 | 1.43 | 1.46 | -0.265 | -0.056 |
| uniform-none-wide-edge | 25 | 21 | 4 | 47 | 8.9 | 1.32 | 1.31 | -0.071 | +0.246 |
| uniform-pairs-full-edge | 41 | 22 | 6 | 29 | 7.2 | 1.33 | 1.46 | +0.041 | +0.026 |
| all `plain`, 174 instances | 33 | 17 | 6 | 42 | 8.4 | 1.32 | 1.38 | +0.019 ± 0.013 | +0.081 ± 0.014 |
| all `judge_like`, 153 instances | – | – | – | – | – | – | – | +0.044 ± 0.015 | +0.121 ± 0.018 |
