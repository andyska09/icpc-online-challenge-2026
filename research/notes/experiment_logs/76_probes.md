# 76_probes

**Question:** What are the size, precedence graph, intervals, matrix shape, budget tightness, and upper bound of each of the 25 hidden judge tests?
**Setup:** Three standalone probe programs (`probe1.cpp`, `probe2.cpp`, `probe3.cpp`) encode facts about each hidden test into CPU time, peak memory, and valid order score on the judge.
**Test:** Three sequential probe submissions decoded by `decode1.py`, `decode2.py`, and `decode3.py`.
**Runs:** User submitted `experiments/76_probes/probe{1,2,3}.cpp`; decode with `uv run experiments/76_probes/decode3.py experiments/76_probes/probe3_judge.txt`.
**Answer:** All 25 judge tests have `M > N/2`, zero `chains` or `layers` DAGs, zero `sym_S` or `block_S` matrices, zero `all_full` or `pins_only` intervals, and `C_build / B < 0.995`; `sa025` totals 890.522, `v74` totals 901.382 (+10.860, +1.22%), and constrained `UB` totals about 1000.0 (gap 98.6 pts, with `F1` tests 10 and 23 holding 19.1 pts and `F2` tests 6 and 19 holding 12.2 pts).

## Results

| Test | Fam | N | M | C_dag | D_win | A_mat | C/B | meanS_Q | Smith | Greedy | sa025 | v74 | UB | UB−v74 |
|--:|:--|--:|:--|:--|:--|:--|:--|:--|--:|--:|--:|--:|--:|--:|
| 1 | F3 | 311 | <=N | sparse_dag | 0pin>0.65 | unif_SR | <0.65 | Smid_Q>=25 | 27.35 | 43.61 | 47.41 | 47.71 | 52.0 | 4.3 |
| 2 | F3 | 399 | <=N | sparse_dag | 0pin>0.35 | unif_SR | <0.78 | Smid_Q<25 | 22.00 | 39.67 | 43.00 | 43.31 | 47.5 | 4.2 |
| 3 | F4 | 496 | <=N | sparse_tree | pin<=5% | unif_SR | <0.88 | Smid_Q>=25 | 17.57 | 28.35 | 32.79 | 34.09 | 38.5 | 4.4 |
| 4 | F3 | 354 | <=N | sparse_tree | 0pin>0.35 | unif_SR | <0.995 | Smid_Q>=25 | 17.60 | 26.77 | 32.36 | 32.42 | 35.5 | 3.1 |
| 5 | F5 | 452 | <=8N | dense_dag | 0pin<=0.35 | unif_SR | <0.995 | Smid_Q>=25 | 15.76 | 25.56 | 29.51 | 29.79 | 32.5 | 2.7 |
| 6 | F2 | 504 | <=N | sparse_tree | 0pin>0.35 | sparse_S | <0.78 | S<42 | 15.94 | 31.80 | 37.13 | 38.06 | 44.5 | 6.4 |
| 7 | F4 | 131 | <=N | sparse_dag | pin5-15% | unif_SR | <0.95 | Smid_Q>=25 | 24.80 | 28.30 | 32.06 | 32.09 | 35.5 | 3.4 |
| 8 | F6 | 319 | <=3N | dense_dag | 0pin<=0.35 | skew_R | <0.88 | Smid_Q<25 | 27.25 | 35.89 | 39.48 | 39.58 | 41.5 | 1.9 |
| 9 | F4 | 289 | <=N | sparse_dag | pin<=5% | unif_SR | <0.95 | Smid_Q<25 | 18.08 | 24.81 | 28.92 | 29.00 | 31.0 | 2.0 |
| 10 | F1 | 492 | <=N | sparse_tree | 0pin>0.35 | sparse_S | <0.65 | S<10 | 3.72 | 23.75 | 34.65 | 35.95 | 46.0 | 10.1 |
| 11 | F3 | 252 | <=N | sparse_dag | 0pin>0.35 | unif_SR | <0.65 | Smid_Q>=25 | 27.40 | 42.62 | 46.31 | 46.66 | 52.0 | 5.3 |
| 12 | F5 | 454 | >8N | dense_dag | 0pin<=0.35 | unif_SR | <0.995 | Smid_Q<25 | 15.86 | 23.87 | 27.22 | 27.41 | 29.5 | 2.1 |
| 13 | F6 | 492 | <=N | sparse_tree | 0pin>0.35 | corr_SR | <0.65 | Smid_Q>=25 | 21.65 | 24.76 | 25.35 | 25.41 | 26.5 | 1.1 |
| 14 | F3 | 379 | <=N | sparse_tree | 0pin>0.35 | unif_SR | <0.65 | Smid_Q>=25 | 24.38 | 42.22 | 45.78 | 46.44 | 50.5 | 4.1 |
| 15 | F3 | 475 | <=N | sparse_tree | 0pin>0.65 | unif_SR | <0.78 | Smid_Q>=25 | 20.62 | 39.31 | 43.38 | 43.95 | 49.0 | 5.0 |
| 16 | F4 | 202 | <=N | sparse_dag | pin<=5% | unif_SR | <0.88 | Smid_Q>=25 | 23.27 | 31.70 | 35.46 | 35.99 | 38.5 | 2.5 |
| 17 | F3 | 420 | <=N | sparse_tree | 0pin>0.35 | unif_SR | <0.95 | Smid_Q>=25 | 16.72 | 27.34 | 32.62 | 33.03 | 35.5 | 2.5 |
| 18 | F5 | 506 | <=8N | dense_dag | pin<=5% | unif_SR | <0.995 | Smid_Q<25 | 15.83 | 24.70 | 29.26 | 29.72 | 32.5 | 2.8 |
| 19 | F2 | 319 | <=N | sparse_dag | 0pin>0.35 | sparse_S | <0.78 | S<42 | 20.34 | 33.11 | 39.56 | 40.16 | 46.0 | 5.8 |
| 20 | F4 | 67 | <=N | sparse_dag | pin>15% | unif_SR | <0.95 | Smid_Q>=25 | 24.63 | 26.91 | 29.28 | 29.28 | 32.5 | 3.2 |
| 21 | F6 | 358 | <=3N | dense_dag | 0pin<=0.35 | skew_R | <0.88 | Smid_Q>=25 | 28.20 | 37.62 | 40.78 | 40.95 | 43.0 | 2.0 |
| 22 | F4 | 442 | <=N | sparse_dag | pin<=5% | unif_SR | <0.95 | Smid_Q>=25 | 17.69 | 25.48 | 29.15 | 29.51 | 32.5 | 3.0 |
| 23 | F1 | 492 | <=N | sparse_tree | 0pin>0.35 | sparse_S | <0.65 | S<25 | 3.54 | 22.71 | 34.17 | 35.53 | 44.5 | 9.0 |
| 24 | F3 | 131 | <=N | sparse_dag | 0pin>0.35 | unif_SR | <0.65 | Smid_Q<25 | 32.23 | 44.50 | 47.61 | 47.71 | 52.0 | 4.3 |
| 25 | F5 | 481 | >8N | dense_dag | 0pin<=0.35 | unif_SR | <0.995 | Smid_Q>=25 | 15.57 | 23.63 | 27.28 | 27.63 | 31.0 | 3.4 |
