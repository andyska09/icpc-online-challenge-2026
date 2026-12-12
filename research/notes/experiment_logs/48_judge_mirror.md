# 48_judge_mirror

**Question:** For each of the judge's 25 tests, which of our kinds and sizes give its points and its changes between the solvers that the judge scored?
**Setup:** The solvers that the judge scored order the agents of our instances of many kinds and sizes at 4.3 s, the organizers' scorer gives the points, and the judge's protocols give the points of the same solvers on its 25 tests.
**Test:** the kind and the size of our instance, matched to each judge test.
**Runs:** `bash experiments/48_judge_mirror/run.sh`
**Answer:** Only in part: if the 0 MB tests have N up to 160 and the 3 MB tests N from 290 to 480 (the peak heap of our solver), each judge test has a kind of ours with a fingerprint distance d² of 0.2 to 5.8, but the mirror set of 100 fresh instances gives the solver of 900.000 922.1 points against 899.4 and shows only 46 % of the gain from the solver of 891.239 (+3.8 against +8.2 for 25 tests), because the three judge tests that lose 2 % to 4 % with that solver have no kind of ours that loses as much each time.

## Results

| test | memory | judge points | judge old / 10 / 30 to 44 in % | best match | d2 | close cells | second kind | d2 | mirror points | mirror old / 10 / 30 to 44 in % | 30 s over 4.3 s in % |
|--:|--:|--:|:--|:--|--:|--:|:--|--:|--:|:--|--:|
| 1 | 0 MB | 47.76 | -1.27 / -0.60 / -0.08 | sparse-none-pinned-mid, 150 | 2.4 | 3 | sparse-local-pinned-loose, 150 | 2.9 | 49.80 | -0.36 / +0.33 / +0.40 | +0.77 |
| 2 | 0 MB | 43.37 | -1.11 / -0.03 / +0.45 | sparse-layers-mixed-loose, 150 | 1.7 | 5 | sparse-chains-pinned-loose, 150 | 3.6 | 40.36 | -0.23 / +0.07 / -0.14 | +0.81 |
| 3 | 3 MB | 33.39 | -0.40 / -1.43 / -0.50 | uniform-chains-full-edge, 400 | 5.8 | 0 | uniform-many-full-edge, 450 | 6.3 | 38.03 | -0.48 / -0.84 / -0.78 | +1.21 |
| 4 | 0 MB | 32.52 | -1.11 / +0.04 / +0.04 | cost uniform-local-pinned-exact, 150 | 0.4 | 2 | sparse-none-pinned-exact, 150 | 1.7 | 34.77 | -0.04 / -0.01 / +0.25 | +0.28 |
| 5 | 3 MB | 29.67 | -0.94 / -0.00 / -0.56 | sparse-none-full-edge, 450 | 2.6 | 1 | cost uniform-local-pinned-exact, 450 | 5.3 | 30.03 | -0.59 / -0.10 / -0.08 | +0.54 |
| 6 | 3 MB | 37.87 | -0.11 / -0.01 / +0.13 | uniform-chains-full-edge, 300 | 0.5 | 8 | uniform-layers-pinned-edge, 300 | 0.8 | 39.14 | -0.21 / -0.20 / -0.39 | +0.71 |
| 7 | 0 MB | 32.06 | +0.01 / -0.02 / +0.06 | gain block-none-mixed-exact, 150 | 0.2 | 10 | uniform-many-full-edge, 150 | 0.3 | 29.84 | -0.04 / -0.04 / -0.03 | +0.30 |
| 8 | 0 MB | 39.58 | -0.52 / +0.02 / -0.09 | sparse-none-pinned-exact, 150 | 1.1 | 8 | sparse-layers-mixed-loose, 150 | 1.1 | 37.59 | +0.28 / +0.13 / +0.19 | +0.59 |
| 9 | 0 MB | 28.94 | -0.29 / -0.38 / +0.09 | uniform-many-mixed-tight, 150 | 3.5 | 5 | corr-chains-full-edge, 150 | 4.1 | 29.10 | -0.04 / +0.06 / +0.12 | +0.15 |
| 10 | 3 MB | 36.19 | -3.64 / -0.68 / -0.35 | block-chains-pinned-mid, 400 | 2.5 | 1 | sparse-none-pinned-tight, 300 | 6.1 | 42.51 | -0.47 / +0.41 / -0.33 | +1.73 |
| 11 | 0 MB | 46.59 | -0.66 / -0.08 / -0.08 | block-chains-pinned-mid, 150 | 1.3 | 4 | sparse-layers-mixed-loose, 150 | 1.6 | 43.88 | +0.05 / -0.18 / -0.19 | +0.44 |
| 12 | 3 MB | 27.26 | +0.01 / +0.24 / +0.06 | gain uniform-many-mixed-tight, 300 | 0.9 | 8 | safe-pairs-wide-edge, 450 | 1.0 | 26.74 | -0.18 / -0.17 / +0.12 | +0.60 |
| 13 | 3 MB | 25.42 | -0.23 / +0.00 / -0.02 | cost uniform-local-pinned-exact, 400 | 1.7 | 4 | mixed block-pairs-wide-edge, 400 | 2.4 | 30.91 | -1.61 / -0.09 / +0.01 | +0.56 |
| 14 | 0 MB | 46.31 | -1.14 / +0.05 / +0.17 | sparse-layers-mixed-loose, 150 | 2.0 | 5 | uniform-none-wide-edge, 150 | 3.8 | 41.83 | -1.19 / +0.13 / +0.04 | +0.49 |
| 15 | 3 MB | 44.03 | -1.74 / +0.00 / +0.14 | block-chains-pinned-mid, 400 | 0.7 | 2 | uniform-none-wide-edge, 450 | 1.9 | 41.89 | -1.21 / +0.18 / +0.20 | +1.91 |
| 16 | 0 MB | 35.65 | +0.03 / -0.16 / +0.08 | sparse-none-pinned-exact, 150 | 0.5 | 17 | corr-pairs-wide-tight, 150 | 0.9 | 37.39 | +0.66 / +1.14 / +1.21 | +0.96 |
| 17 | 3 MB | 32.85 | -2.05 / -0.09 / -0.22 | block-chains-pinned-mid, 400 | 2.5 | 2 | cost uniform-local-pinned-exact, 450 | 4.9 | 37.84 | +0.05 / -0.17 / -0.19 | +0.96 |
| 18 | 3 MB | 29.62 | -0.08 / +0.33 / +0.58 | mixed block-pairs-wide-edge, 400 | 3.4 | 1 | block-chains-pinned-mid, 400 | 6.1 | 29.50 | -0.19 / -0.28 / -0.02 | +0.55 |
| 19 | 0 MB | 40.10 | -0.37 / -0.15 / -0.21 | sparse-layers-mixed-loose, 150 | 0.9 | 15 | safe-pairs-wide-edge, 150 | 1.1 | 38.62 | -0.57 / +0.34 / -0.14 | +0.01 |
| 20 | 0 MB | 29.27 | -0.04 / -0.04 / +0.02 | gain block-none-mixed-exact, 150 | 1.4 | 10 | uniform-many-mixed-tight, 150 | 1.6 | 30.79 | +0.13 / -0.03 / +0.02 | +0.35 |
| 21 | 0 MB | 40.96 | -0.58 / +0.17 / -0.09 | sparse-layers-mixed-loose, 150 | 0.8 | 11 | sparse-none-pinned-exact, 150 | 1.7 | 44.72 | -0.88 / -0.00 / -0.13 | +0.37 |
| 22 | 3 MB | 29.47 | -1.03 / -0.10 / -0.06 | cost uniform-local-pinned-exact, 450 | 0.2 | 8 | sparse-none-full-edge, 450 | 0.5 | 27.60 | -1.04 / -0.00 / +0.13 | +0.85 |
| 23 | 3 MB | 35.29 | -3.85 / -0.79 / +0.74 | block-chains-pinned-mid, 400 | 4.0 | 1 | sparse-none-pinned-tight, 300 | 10.2 | 45.72 | -0.15 / +0.10 / +0.18 | +1.17 |
| 24 | 0 MB | 47.64 | -0.14 / -0.02 / -0.38 | corr-local-full-edge, 150 | 2.7 | 7 | sparse-layers-mixed-loose, 150 | 3.3 | 45.29 | -0.19 / -0.15 / -0.12 | +0.14 |
| 25 | 3 MB | 27.60 | -0.77 / -0.20 / +0.32 | gain sparse-none-full-mid, 300 | 1.3 | 9 | gain uniform-many-mixed-tight, 300 | 2.0 | 28.21 | -0.74 / -0.15 / +0.00 | +0.20 |
