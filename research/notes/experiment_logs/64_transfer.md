# 64_transfer

**Question:** Does the new solver beat both earlier solvers on a separate set of large instances?
**Setup:** The organizers' scorer compares the three solvers on the 51 `judge_like` cases with 500 agents at 4.3 s.
**Test:** Three solvers with the order of the runs rotated between cases.
**Runs:** `uv run experiments/64_transfer/run.py`
**Answer:** The new solver beat version 50 and tied version 54 within one standard error. All 153 orders were valid. The longest run took 4.338 s.

## Results

| Version 63 against | Wins in 51 | Change per instance ± standard error | Wins in 33 with constraints | Change with constraints ± standard error |
|:--|--:|--:|--:|--:|
| 50 | 38 | +0.1454 ± 0.0294 | 31 | +0.2415 ± 0.0335 |
| 54 | 31 | +0.0183 ± 0.0263 | 17 | −0.0055 ± 0.0383 |
