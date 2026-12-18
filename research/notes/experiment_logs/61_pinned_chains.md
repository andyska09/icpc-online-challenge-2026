# 61_pinned_chains

**Question:** Does the gain from early cost pressure hold on fresh chains as the share of fixed agents changes?
**Setup:** The organizers' scorer checks `experiments/59_cost_first/main.cpp` on 48 new instances with 400 agents, 20 chains and independent random gains and risks at 4.3 s.
**Test:** Three initial cost weights and three shares of fixed agents.
**Runs:** `uv run experiments/61_pinned_chains/run.py`
**Answer:** Doubling the initial weight won 41 of 48 times and gained 0.278 points per case. Quadrupling it lost 0.076.

## Results

| Share fixed | Cases | Wins at 2× | Change at 2× ± standard error | Wins at 4× | Change at 4× ± standard error |
|:--|--:|--:|--:|--:|--:|
| 3% | 16 | 14 | +0.228 ± 0.072 | 8 | +0.011 ± 0.085 |
| 10% | 16 | 13 | +0.331 ± 0.073 | 4 | −0.221 ± 0.095 |
| 20% | 16 | 14 | +0.274 ± 0.045 | 9 | −0.017 ± 0.072 |
| All | 48 | 41 | +0.278 ± 0.037 | 21 | −0.076 ± 0.050 |
