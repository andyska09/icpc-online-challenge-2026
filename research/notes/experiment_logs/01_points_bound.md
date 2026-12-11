# 01_points_bound

**Question:** What is each term of the points, and what is the most that an instance can give?
**Setup:** `tools/brute.cpp` tries every order of 1000 random instances with at most 9 agents, `tools/bound.cpp` computes the upper bound of [points_bound.md](../points_bound.md), and the organizers' scorer checks our points.
**Test:** the family of the instance, three values.
**Runs:** `bash experiments/01_points_bound/run.sh`
**Answer:** Three terms change with the order, ln(Q+G), -0.002E and -Cost/B, and the bound held on all 1000 instances at 1.22 times the best points on average (worst 3.39), with Smith's order at the least cost and our points equal to the scorer's to 5e-11.

## Results

| family: mean / worst | instances | bound/best | cost: constraints | cost: coupling | neighbour: assignment | neighbour: constraints | neighbour: coupling |
|:--|--:|--:|--:|--:|--:|--:|--:|
| free | 400 | 1.050 / 1.227 | 1.000 / 1.000 | 1.025 / 1.208 | 1.009 / 1.175 | 1.000 / 1.000 | 1.015 / 1.143 |
| tight | 400 | 1.408 / 2.663 | 1.134 / 1.919 | 1.012 / 1.339 | 1.009 / 1.141 | 1.208 / 2.271 | 1.005 / 1.206 |
| degenerate | 176 | 1.197 / 3.390 | 1.068 / 1.928 | 1.010 / 1.188 | 1.005 / 1.096 | 1.091 / 3.390 | 1.008 / 1.177 |
| all | 976 | 1.223 / 3.390 | 1.067 / 1.928 | 1.017 / 1.339 | 1.008 / 1.175 | 1.102 / 3.390 | 1.010 / 1.206 |
