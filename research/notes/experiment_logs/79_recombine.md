# 79_recombine

**Question:** Can two short runs or a search in windows of 16 to 24 agents beat one long run?
**Setup:** The organizers' scorer compares orders on the first seed of all 25 mirror3 tests against the saved scores of v74 at 4.3 seconds.
**Test:** The faster solver tries two ways to finish a search, alone and together.
**Runs:** `uv run --offline experiments/79_recombine/run.py`
**Answer:** The best combination lost 0.1224% against v74, with all 75 orders valid.

## Results

| Search | Wins in 25 | Total change | Mean points per case ± standard error | Max time |
|:--|--:|--:|--:|--:|
| Merge two orders from both ends | 8 | −0.1282% | −0.0496 ± 0.0272 | 4.386 s |
| Beam of 128 orders per window | 6 | −0.2458% | −0.0951 ± 0.0309 | 4.390 s |
| Both | 12 | −0.1224% | −0.0474 ± 0.0289 | 4.387 s |
