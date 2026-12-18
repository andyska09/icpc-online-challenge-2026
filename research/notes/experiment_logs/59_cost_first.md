# 59_cost_first

**Question:** Can the search gain points by giving cost more weight early on?
**Setup:** The organizers' scorer compares orders from `experiments/59_cost_first/main.cpp` on 100 `mirror2` instances at 4.3 s.
**Test:** Start with three weights on cost and return to the real weight by 65% of the time.
**Runs:** `uv run experiments/59_cost_first/run.py`
**Answer:** Doubling the weight saved cost but lost almost as much in gain and risk. Only the chains with 10% fixed agents showed a large gain.

## Results

| Set | Weight | Wins | Change per instance ± standard error | Mean change in −Cost/B | Mean change in log gain and risk |
|:--|--:|--:|--:|--:|--:|
| 20 uniform chains | 2 | 13 | +0.159 ± 0.066 | +0.0222 | −0.0172 |
| 20 uniform chains | 0.5 | 3 | −0.342 ± 0.064 | −0.0191 | +0.0087 |
| All 100 | 2 | 42 | −0.012 ± 0.029 | +0.0062 | −0.0062 |
| All 100 | 0.5 | 39 | −0.070 ± 0.030 | −0.0057 | +0.0036 |
