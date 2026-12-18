# 58_interleave

**Question:** Can we gain more by moving groups during the search at the same time limit?
**Setup:** The organizers' scorer compares orders from `experiments/58_interleave/main.cpp` with the cooling solver on `mirror2` at 4.3 s.
**Test:** Merge parts of two chains with the rest of the order, or move six separate agents at once.
**Runs:** `uv run experiments/58_interleave/run.py`
**Answer:** Both moves lost points at equal time. All 300 orders were valid and the longest run took 4.324 s.
**Judge:** 899.632 on the 25 preliminary tests with `INTERLEAVE = 1`. Report received 2026-12-18.

## Results

| Move | Wins in 100 | Change per instance ± standard error | Change on 28 chains | Change on 12 chains with 10% fixed |
|:--|--:|--:|--:|--:|
| Parts of two chains | 39 | −0.052 ± 0.024 | −0.043 ± 0.062 | −0.002 ± 0.066 |
| Six separate agents | 44 | −0.028 ± 0.016 | −0.037 ± 0.035 | −0.072 ± 0.058 |
