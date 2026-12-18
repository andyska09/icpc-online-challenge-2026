# 63_selective

**Question:** Can we gain points at equal time by choosing the search from the constraints?
**Setup:** The organizers' scorer compares the new solver with both earlier solvers on `mirror2` and dev at 4.3 s.
**Test:** Use slow cooling and 0.30 s of local search under constraints. Double the early cost weight on pinned chains when the mean cost of a random order reaches 80% of the budget.
**Runs:** `bash experiments/63_selective/run.sh`
**Answer:** Version 63 gained 0.168 points per case over version 50 on `mirror2` and 0.011 on dev. All 280 orders were valid. It passed the standard check and matched all 48 unconstrained orders at fixed work.
**Judge:** 900.877 on the 25 preliminary tests, 2026-12-18. Version 63 beat version 50 by 1.270 points overall but lost 0.495 across tests 10, 17 and 23.

## Results

| Set | Cases | Mean points | Change vs 50 ± standard error | Change vs 54 ± standard error | Longest run |
|:--|--:|--:|--:|--:|--:|
| dev | 180 | 32.3482 | +0.0111 ± 0.0042 | +0.0044 ± 0.0035 | 4.330 s |
| dev with constraints | 140 | 29.0022 | +0.0149 ± 0.0052 | +0.0012 ± 0.0038 | 4.330 s |
| mirror2 | 100 | 36.0073 | +0.1684 ± 0.0304 | +0.0873 ± 0.0266 | 4.325 s |
| mirror2 with constraints | 92 | 36.6799 | +0.1830 ± 0.0326 | +0.0912 ± 0.0288 | 4.325 s |
| mirror2 chains with 10% fixed | 12 | 32.3080 | +0.7394 ± 0.0764 | +0.3393 ± 0.0869 | 4.315 s |
