# 70_indep_lap

**Question:** Can DAG-separated independent-set assignment with rank-1 Frank-Wolfe and cycle extraction gain 2% over short v63 and beat long v63?
**Setup:** The organizers' scorer compares independent-set assignment (both post-hoc from 4.3 s v63 and interleaved inside a 4.3 s search) with fresh v63 runs at 4.3 and 30 seconds on the 48 benchmark cases.
**Test:** Post-hoc passes with singletons and length 2–3 blocks (no SA), and equal-time 4.3 s interleaved SA plus independent-set assignment.
**Runs:** `uv run experiments/70_indep_lap/run.py`
**Answer:** [Independent-set LAP](../indep_lap.md) post-hoc gained +0.13961% over short v63 (+1.48961% on `uniform-none-mixed-edge` in 0.529 s, 0% on 8 families) and equal-time 4.3 s hybrid lost −0.08357%, with all 96 outputs valid.

## Results

| Method | Points on 48 | vs 4.3 s | vs 30 s | none-mixed vs 4.3 s | Wins vs 4.3 s | Mean time | New joins |
|:--|--:|--:|--:|--:|--:|--:|--:|
| v63 at 4.3 s | 1697.350905 | — | −1.308% | — | — | 4.336 s | — |
| v63 at 30 s | 1719.852610 | +1.326% | — | — | — | 30.031 s | — |
| post (no SA) | 1699.720561 | +0.13961% | −1.17057% | +1.48961% | 8 | 0.081 s | 12.02 |
| hybrid4 (4.3 s) | 1695.932396 | −0.08357% | −1.39083% | +0.63168% | 23 | 4.322 s | — |
