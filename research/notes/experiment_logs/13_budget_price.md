# 13_budget_price

**Question:** Does a price on the Cost inside the search, which grows while the budget stops moves, add points where the budget binds?
**Setup:** `experiments/13_budget_price/main.cpp` is the best solver whose search subtracts mu times Cost / B from the value of an order (it still picks the best order by the points), it orders 12 instances without constraints whose budget is 1.02 to 1.3 times the least Cost (N = 200 and 500) at 2 s, and the organizers' scorer gives the points.
**Test:** mu, four values, one of them adapts.
**Runs:** `bash experiments/13_budget_price/run.sh`
**Answer:** No: the price that adapts gives -0.006 ± 0.024 points for each instance, a fixed price of 0.5 gives -0.012 ± 0.017, and the fixed prices 2 and 8 lose 0.21 and 0.37.

## Results

| mu | budget 1.02 | budget 1.1 | budget 1.3 | all | all minus mu 0 ± standard error |
|:--|--:|--:|--:|--:|--:|
| 0 | 32.528 | 34.935 | 40.377 | 35.947 | |
| 0.5 | 32.507 | 34.960 | 40.339 | 35.935 | -0.012 ± 0.017 |
| 2 | 32.300 | 34.725 | 40.171 | 35.732 | -0.215 ± 0.022 |
| 8 | 32.131 | 34.638 | 39.954 | 35.575 | -0.372 ± 0.033 |
| adapts | 32.510 | 34.970 | 40.343 | 35.941 | -0.006 ± 0.024 |
