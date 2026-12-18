# 56_chain_start

**Question:** Does the cost of merging pairs of chains help the search pick a better starting order?
**Setup:** The organizers' scorer checks `experiments/56_chain_start/main.cpp` at 4.3 s on instances with chains and at least 150 agents in `mirror2`, `judge_like`, dev and holdout.
**Test:** Three starts use the old rule, the extra cost of each choice across all pairs of chains, or that cost with gain and risk.
**Runs:** `uv run experiments/56_chain_start/run.py`
**Answer:** Across 70 instances, the two new starts lost 0.002 and 0.015 points per instance on average.

## Results

| Intervals | Count | Old points | Cost only, extra points ± standard error | Cost, gain and risk, extra points ± standard error |
|:--|--:|--:|--:|--:|
| 10 % pinned | 12 | 32.042 | −0.042 ± 0.076 | −0.023 ± 0.070 |
| 3 % pinned | 23 | 42.442 | +0.037 ± 0.030 | +0.007 ± 0.024 |
| Full | 35 | 37.575 | −0.013 ± 0.027 | −0.027 ± 0.025 |
| All | 70 | 38.226 | −0.002 ± 0.021 | −0.015 ± 0.019 |
