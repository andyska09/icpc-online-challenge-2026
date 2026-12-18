# 55_reinsert

**Question:** How many more points can we get by moving many agents together after the search ends?
**Setup:** The organizers' scorer compares the same 100 final orders from `experiments/54_cooling/main.cpp` on `mirror2` before and after one extra second of search.
**Test:** Three ways to split the movable agents into lists and find a new order that keeps each list in order.
**Runs:** `bash experiments/55_reinsert/run.sh`
**Answer:** Two chains gained the most, but one case gave 1.285 of the 2.989 extra points. All 300 orders were valid.

## Results

| Lists merged with the rest | Wins in 100 | Change per instance ± standard error | Change on 12 chains with 10% fixed ± standard error |
|:--|--:|--:|--:|
| Random half | 35 | +0.0064 ± 0.0017 | +0.0276 ± 0.0106 |
| Six separate agents | 51 | +0.0172 ± 0.0040 | +0.0385 ± 0.0103 |
| Two paths of precedence edges | 49 | +0.0299 ± 0.0133 | +0.0610 ± 0.0144 |
