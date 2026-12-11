# 22_safety

**Question:** For how many of 10,000 legal instances with hard budgets and constraints does the best solver print an invalid order?
**Setup:** `tools/gen_legal.cpp` writes 10,000 instances in 10 classes that each hide a valid order, the best solver orders each at 0.5 s, and again at 4.3 s if that order is invalid, and the organizers' scorer checks each output.
**Test:** the class of the instance, 10 values.
**Runs:** `bash experiments/22_safety/run.sh`
**Answer:** For 6 of 10,000: at 4.3 s the order is invalid for 3 of the 1,500 instances whose budget is at a local optimum of Cost and for 3 of the 300 instances with 500 agents, and all 6 have precedence and a budget at the Cost of a local optimum or 1 above it.

## Results

| class | instances | valid at 0.5 s | valid at 4.3 s |
|:--|--:|--:|--:|
| degenerate | 1000 | 1000 | 1000 |
| loose | 1000 | 1000 | 1000 |
| max_edges | 500 | 500 | 500 |
| pinned | 500 | 499 | 500 |
| n500 | 300 | 297 | 297 |
| format | 500 | 500 | 500 |
| smith_tight | 1500 | 1500 | 1500 |
| small_brute | 1700 | 1700 | 1700 |
| locopt_tight | 1500 | 1497 | 1497 |
| random_tight | 1500 | 1500 | 1500 |
