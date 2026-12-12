# 51_pin_share

**Question:** Which kind of instance with 300 to 450 agents makes the solver of 891.239 lose 2 % to 4 % against the solver of 900.000 each time, at 33 to 36 points, as the judge's tests 10, 17 and 23 do, and how many points does a run of 30 s add there to the best solver?
**Setup:** New kinds of intervals in `tools/gen.py` pin a larger share of the agents, the solvers that the judge scored and the best solver order the agents of a grid of such kinds with 400 agents at 4.3 s and at 30 s, and the organizers' scorer gives the points.
**Test:** the share of pinned agents, four values, the precedence, four values, the budget, three values, the shape, two values, and the family, two values.
**Runs:** `bash experiments/51_pin_share/run.sh`
**Answer:** A larger share of pinned agents alone does not do it, but chain precedence with a budget at the edge and 10 % pinned agents does: on 4 new instances `uniform-chains-pin10-edge` with 400 agents has 32.86 points, the solver of 891.239 loses 1.6 % to 9.5 % there (4.8 % on average), its d² to tests 10, 17 and 23 is 2.9, 0.9 and 2.8 against 6.7, 8.5 and 11.0 for `block-chains-pinned-mid`, a run of 30 s adds +2.23 ± 0.39 % (+0.74 ± 0.13 points) to the best solver there, and the set `mirror2` with this kind for the three tests shows 65 % of the judge's gain from the solver of 891.239 (+5.3 against +8.2 for 25 tests, 46 % with `mirror`).

## Results

| test | judge points | judge old / 10 / 30 to 44 in % | rank | cell | d2 grid | grid points | grid old / 10 / 30 to 44 in % | d2 confirm | confirm points | confirm old / 10 / 30 to 44 in % | best 30 s over 4.3 s in % |
|--:|--:|:--|--:|:--|--:|--:|:--|--:|--:|:--|--:|
| 10 | 36.19 | -3.64 / -0.68 / -0.35 | 1 | block-chains-pinned-edge, 400 | 1.1 | 34.39 | -2.75 / -0.01 / -0.16 | 32.6 | 27.74 | -0.82 / +0.24 / -0.11 | +2.25 ± 0.56 |
| 10 | 36.19 | -3.64 / -0.68 / -0.35 | 2 | uniform-chains-pin10-edge, 400 | 1.8 | 32.22 | -3.67 / -0.13 / +0.23 | 2.9 | 32.86 | -4.81 / -0.44 / -0.21 | +2.23 ± 0.39 |
| 10 | 36.19 | -3.64 / -0.68 / -0.35 | 3 | uniform-local-pin25-tight, 400 | 1.9 | 31.62 | -2.27 / -0.85 / -0.07 | 4.7 | 31.13 | -1.33 / -0.56 / +0.22 | +1.29 ± 0.20 |
| 10 | 36.19 | -3.64 / -0.68 / -0.35 | 83 | block-chains-pinned-mid, 400 | 25.8 | 46.60 | -0.99 / +0.20 / +0.16 | 6.7 | 44.93 | -1.40 / +0.11 / -0.06 | +1.20 ± 0.35 |
| 17 | 32.85 | -2.05 / -0.09 / -0.22 | 1 | cost block-local-pinned-edge, 400 | 1.8 | 41.16 | -0.97 / -0.09 / -0.16 | 10.2 | 31.07 | -0.56 / -0.07 / -0.04 | +0.49 ± 0.11 |
| 17 | 32.85 | -2.05 / -0.09 / -0.22 | 2 | block-chains-pinned-edge, 400 | 2.8 | 34.39 | -2.75 / -0.01 / -0.16 | 17.2 | 27.74 | -0.82 / +0.24 / -0.11 | +2.25 ± 0.56 |
| 17 | 32.85 | -2.05 / -0.09 / -0.22 | 3 | uniform-local-pin25-tight, 400 | 3.0 | 31.62 | -2.27 / -0.85 / -0.07 | 7.5 | 31.13 | -1.33 / -0.56 / +0.22 | +1.29 ± 0.20 |
| 17 | 32.85 | -2.05 / -0.09 / -0.22 | 89 | block-chains-pinned-mid, 400 | 20.9 | 46.60 | -0.99 / +0.20 / +0.16 | 8.5 | 44.93 | -1.40 / +0.11 / -0.06 | +1.20 ± 0.35 |
| 23 | 35.29 | -3.85 / -0.79 / +0.74 | 1 | uniform-chains-pin10-edge, 400 | 2.1 | 32.22 | -3.67 / -0.13 / +0.23 | 2.8 | 32.86 | -4.81 / -0.44 / -0.21 | +2.23 ± 0.39 |
| 23 | 35.29 | -3.85 / -0.79 / +0.74 | 2 | uniform-local-pin25-tight, 400 | 2.2 | 31.62 | -2.27 / -0.85 / -0.07 | 5.6 | 31.13 | -1.33 / -0.56 / +0.22 | +1.29 ± 0.20 |
| 23 | 35.29 | -3.85 / -0.79 / +0.74 | 3 | block-chains-pinned-edge, 400 | 4.8 | 34.39 | -2.75 / -0.01 / -0.16 | 39.8 | 27.74 | -0.82 / +0.24 / -0.11 | +2.25 ± 0.56 |
| 23 | 35.29 | -3.85 / -0.79 / +0.74 | 96 | block-chains-pinned-mid, 400 | 44.4 | 46.60 | -0.99 / +0.20 / +0.16 | 11.0 | 44.93 | -1.40 / +0.11 / -0.06 | +1.20 ± 0.35 |
| 3 | 33.39 | -0.40 / -1.43 / -0.50 | 1 | uniform-layers-pin25-tight, 400 | 1.2 | 32.09 | -0.74 / -1.02 / -0.34 |  |  |  |  |
| 3 | 33.39 | -0.40 / -1.43 / -0.50 | 2 | uniform-layers-pin10-tight, 400 | 1.5 | 34.04 | +0.14 / -0.72 / +0.11 |  |  |  |  |
| 3 | 33.39 | -0.40 / -1.43 / -0.50 | 3 | uniform-local-pin25-tight, 400 | 1.9 | 31.62 | -2.27 / -0.85 / -0.07 | 3.8 | 31.13 | -1.33 / -0.56 / +0.22 | +1.29 ± 0.20 |
| 3 | 33.39 | -0.40 / -1.43 / -0.50 | 139 | block-chains-pinned-mid, 400 | 22.9 | 46.60 | -0.99 / +0.20 / +0.16 | 10.8 | 44.93 | -1.40 / +0.11 / -0.06 | +1.20 ± 0.35 |
| 5 | 29.67 | -0.94 / -0.00 / -0.56 | 1 | uniform-local-pin50-mid, 400 | 2.0 | 31.96 | -0.86 / -0.41 / +0.31 |  |  |  |  |
| 5 | 29.67 | -0.94 / -0.00 / -0.56 | 2 | uniform-chains-pin25-tight, 400 | 2.1 | 27.54 | -1.74 / -0.92 / -0.59 |  |  |  |  |
| 5 | 29.67 | -0.94 / -0.00 / -0.56 | 3 | cost block-chains-pinned-tight, 400 | 2.8 | 26.66 | -1.16 / -0.62 / -1.23 |  |  |  |  |
| 5 | 29.67 | -0.94 / -0.00 / -0.56 | 108 | block-chains-pinned-mid, 400 | 22.2 | 46.60 | -0.99 / +0.20 / +0.16 | 17.3 | 44.93 | -1.40 / +0.11 / -0.06 | +1.20 ± 0.35 |
| 18 | 29.62 | -0.08 / +0.33 / +0.58 | 1 | cost block-none-pin25-tight, 400 | 0.9 | 36.51 | +0.05 / +0.33 / +0.51 |  |  |  |  |
| 18 | 29.62 | -0.08 / +0.33 / +0.58 | 2 | cost block-none-pin25-edge, 400 | 1.3 | 36.04 | +0.21 / +0.48 / +0.57 |  |  |  |  |
| 18 | 29.62 | -0.08 / +0.33 / +0.58 | 3 | cost block-chains-pinned-mid, 400 | 2.3 | 28.63 | +0.36 / +0.51 / -0.55 |  |  |  |  |
| 18 | 29.62 | -0.08 / +0.33 / +0.58 | 123 | block-chains-pinned-mid, 400 | 24.8 | 46.60 | -0.99 / +0.20 / +0.16 | 17.4 | 44.93 | -1.40 / +0.11 / -0.06 | +1.20 ± 0.35 |
