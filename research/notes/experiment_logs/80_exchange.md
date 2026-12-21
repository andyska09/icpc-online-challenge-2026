# 80_exchange

**Question:** Can two blocks trade places and pick their best new positions independently?
**Setup:** The organizers' scorer compares orders on the first seed of all 25 mirror3 tests against v74 at 4.3 seconds.
**Test:** Two rates for an exchange of equal length blocks, followed by checks on fresh cases for any winner.
**Runs:** `uv run --offline experiments/80_exchange/run.py`
**Answer:** An exchange every eight draws gained 0.0903% in total on all 100 cases and improved the mean in all six families.

## Results

| Draw rate | Cases | Wins | Total change | Mean points per case ± standard error | Max time |
|:--|--:|--:|--:|--:|--:|
| 1 in 48 | 25 | 17 | +0.1051% | +0.0407 ± 0.0249 | 4.319 s |
| 1 in 8 | 25 | 16 | +0.1482% | +0.0574 ± 0.0239 | 4.324 s |
| 1 in 8, fresh | 75 | 47 | +0.0710% | +0.0275 ± 0.0135 | 4.320 s |
| 1 in 8, all | 100 | 63 | +0.0903% | +0.0350 ± 0.0118 | 4.324 s |
