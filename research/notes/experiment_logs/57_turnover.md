# 57_turnover

**Question:** Can we gain points by adjusting the temperature to how many neighbours change?
**Setup:** The organizers' scorer gives the points of the two solvers on `mirror2` at 4.3 s.
**Test:** Every 2 % of the search, compare the share of changed pairs with three targets and test the best target on fresh instances.
**Runs:** `uv run experiments/57_turnover/run.py`
**Answer:** No. One case gave 1.522 of the 1.574 extra points in the screen, and the winner lost 0.016 points per fresh instance.

## Results

| Set | Power of time left in target | Instances | Wins | Difference from cooling per instance ± standard error |
|:--|--:|--:|--:|--:|
| Screen | 0.5 | 33 | 20 | −0.017 ± 0.034 |
| Screen | 1.5 | 33 | 21 | +0.017 ± 0.046 |
| Screen | 3 | 33 | 19 | +0.048 ± 0.062 |
| Fresh | 3 | 67 | 37 | −0.016 ± 0.028 |
