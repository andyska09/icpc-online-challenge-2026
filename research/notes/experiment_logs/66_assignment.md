# 66_assignment

**Question:** Can a global assignment keep enough good edges in a feasible order to beat v63 at 4.3 and 30 seconds?

**Setup:** The organizers' scorer checks orders on 36 large `judge_like` cases and 12 pinned chains from `mirror2`.

**Test:** Compare both v63 times, one unpriced assignment, 24 priced assignments with conflict feedback and the same 25.7 seconds of refinement from the best feasible reconstruction or the 4.3-second order.

**Runs:** `uv run experiments/66_assignment/run.py`

**Answer:** [Assignment repair](../assignment_repair.md) with refinement gained 0.090% over short v63 but lost 1.296% to long v63 and 0.552% to the same refinement without assignment.

## Results

| Method | Valid | Total points | Change vs 4.3 s | Change vs 30 s | Wins vs 4.3 s |
|:--|--:|--:|--:|--:|--:|
| v63 at 4.3 s | 48/48 | 1699.1524 | — | −1.385% | — |
| v63 at 30 s | 48/48 | 1723.0145 | +1.404% | — | 48 |
| Unpriced repair | 21/48 | 597.3107 | −64.847% | −65.333% | 0 |
| Best of 24 priced repairs | 48/48 | 1570.9587 | −7.545% | −8.825% | 0 |
| Short v63 plus refinement | 48/48 | 1710.1228 | +0.646% | −0.748% | 47 |
| Best priced repair plus refinement | 48/48 | 1700.6764 | +0.090% | −1.296% | 33 |
