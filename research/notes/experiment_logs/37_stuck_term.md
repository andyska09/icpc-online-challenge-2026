# 37_stuck_term

**Question:** Under constraints, which term makes the search stuck: the Cost, gain and risk, or their mix?
**Setup:** `experiments/37_stuck_term/strip.py` writes two copies of each instance with constraints of the family `plain` with 300 or 500 agents, one with all output lengths at 0, so that only gain and risk change with the order, and one with S and R at 0, so that only the Cost changes, `solver/main.cpp` orders the agents of the instances and of their copies, and the organizers' scorer gives the points of a run of 30 s against a run of 4.3 s.
**Test:** the terms that change with the order, three values, for each of 16 kinds and two sizes.
**Runs:** `bash experiments/37_stuck_term/run.sh`
**Answer:** Mostly gain and risk: from 4.3 s to 30 s the points rise by 1.06 ± 0.10 % with all terms, 0.74 ± 0.10 % with only gain and risk and 0.09 ± 0.04 % with only the Cost (0.00 on the kinds with only precedence or only intervals, 1.09 on `block-chains-pinned-mid`), so the Cost alone is not stuck, and the rest, about 0.2 %, comes from the mix.

## Results

| kind | all terms: 30 s against 4.3 s in % | only gain and risk | only Cost |
|:--|--:|--:|--:|
| uniform-chains-full-edge | +1.74 | +1.31 | +0.01 |
| uniform-layers-full-edge | +0.93 | +0.29 | +0.01 |
| uniform-local-full-edge | +1.16 | +0.58 | +0.01 |
| uniform-many-full-edge | +0.63 | +0.63 | -0.01 |
| uniform-pairs-full-edge | +0.29 | +0.15 | +0.00 |
| uniform-none-mixed-edge | +1.77 | +1.42 | +0.00 |
| uniform-none-narrow-edge | +0.06 | -0.00 | +0.00 |
| uniform-none-pinned-edge | +1.64 | +0.21 | +0.00 |
| uniform-none-wide-edge | +1.00 | +0.25 | +0.00 |
| block-chains-pinned-mid | +1.62 | +0.67 | +1.09 |
| corr-pairs-wide-tight | +0.44 | +0.33 | +0.10 |
| safe-pairs-wide-edge | +0.66 | +0.44 | +0.07 |
| sparse-layers-pinned-edge | +1.54 | +2.19 | +0.03 |
| uniform-layers-pinned-edge | +1.47 | +1.20 | +0.05 |
| uniform-local-pinned-tight | +1.60 | +1.23 | +0.10 |
| uniform-many-mixed-tight | +0.48 | +1.01 | +0.05 |
| all, 64 instances | +1.06 ± 0.10 | +0.74 ± 0.10 | +0.09 ± 0.04 |
| N = 300, 32 instances | +0.79 ± 0.08 | +0.54 ± 0.11 | +0.10 ± 0.07 |
| N = 500, 32 instances | +1.34 ± 0.17 | +0.95 ± 0.15 | +0.09 ± 0.04 |
| precedence only, 20 instances | +0.95 ± 0.15 | +0.59 ± 0.13 | +0.00 ± 0.00 |
| intervals only, 16 instances | +1.11 ± 0.26 | +0.47 ± 0.17 | +0.00 ± 0.00 |
| both, 28 instances | +1.11 ± 0.13 | +1.01 ± 0.17 | +0.21 ± 0.09 |
