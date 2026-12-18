# 60_free_slots

**Question:** Can we gain points by first searching only the free positions between fixed agents?
**Setup:** The organizers' scorer compares the new solver with cooling at 4.3 s on cases with precedence, fixed agents and full intervals for the rest.
**Test:** Keep the bounds imposed by fixed agents, remove them, then restore them and search again with three splits of the time and heat.
**Runs:** `uv run experiments/60_free_slots/run.py`
**Answer:** The best split gained 0.127 points per case in the screen but only 0.033 on fresh cases, less than one standard error.

## Results

| Set | Time without fixed agents | Restart heat | Wins | Change per case ± standard error | 3% fixed | 10% fixed |
|:--|--:|--:|--:|--:|--:|--:|
| `mirror2` | 35% | 0.10 | 21/32 | +0.127 ± 0.051 | +0.128 ± 0.075 | +0.124 ± 0.062 |
| `mirror2` | 50% | 0.05 | 12/32 | −0.093 ± 0.073 | +0.107 ± 0.077 | −0.426 ± 0.078 |
| `mirror2` | 65% | 0.025 | 6/32 | −0.228 ± 0.081 | +0.027 ± 0.071 | −0.653 ± 0.091 |
| `judge_like` | 35% | 0.10 | 11/27 | +0.033 ± 0.055 | +0.033 ± 0.055 | — |
