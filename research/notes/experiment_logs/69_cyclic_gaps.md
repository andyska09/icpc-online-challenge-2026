# 69_cyclic_gaps

**Question:** Can two-gap and three-gap cyclic transfers between pinned gaps gain 2% over short v63 and beat long v63?
**Setup:** The organizers' scorer compares orders after cyclic gap transfers with fresh v63 runs at 4.3 and 30 seconds on 27 saved pinned instances.
**Test:** Two-gap and three-gap transfers at gap limits 8 and 12 with exact internal DP, plus all gaps using exact DP up to 10 and optimal single reinsertion above 10.
**Runs:** `uv run experiments/69_cyclic_gaps/run.py`
**Answer:** [Gap transfers](../cyclic_gaps.md) at gap limit 8 gained only +0.01342% over short v63, while all-gaps three-gap transfers gained +0.59516% (+0.45002% on `pin10`, +2.50002% on `local-pinned`) and nearly doubled two-gap transfers (+0.34778%) but still lost −2.62242% to long v63, with all 162 outputs valid.

## Results

| Method | Points on 27 | vs 4.3 s | vs 30 s | pin10 vs 4.3 s | Wins vs 4.3 s | Mean extra time | New joins |
|:--|--:|--:|--:|--:|--:|--:|--:|
| v63 at 4.3 s | 1009.979222 | — | −3.199% | — | — | — | — |
| v63 at 30 s | 1043.351278 | +3.304% | — | — | — | — | — |
| cap8_int | 1010.028756 | +0.00490% | −3.19380% | +0.00000% | 1 | 0.027 s | 0.11 |
| cap8_2gap | 1010.101786 | +0.01214% | −3.18680% | +0.01614% | 8 | 0.029 s | 2.63 |
| cap8_3gap | 1010.114780 | +0.01342% | −3.18555% | +0.02108% | 10 | 0.029 s | 3.96 |
| cap12_3gap | 1010.966521 | +0.09775% | −3.10392% | +0.19299% | 18 | 0.255 s | 14.04 |
| all_2gap | 1013.491681 | +0.34778% | −2.86189% | +0.22277% | 22 | 1.090 s | 24.22 |
| all_3gap | 1015.990256 | +0.59516% | −2.62242% | +0.45002% | 24 | 1.493 s | 41.07 |
