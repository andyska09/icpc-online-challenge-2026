# 81_rejoin

**Question:** Can we improve a route by replacing its worst parts or by moving whole sections?
**Setup:** The organizers' scorer compares orders on the first seed of all 25 mirror3 tests against the saved v74 scores at 4.3 seconds.
**Test:** Four changes to the end of the search and a second pass on fresh cases for the winner.
**Runs:** `uv run --offline experiments/81_rejoin/run.py`
**Answer:** New joins gained 0.1685% on the first cases but only 0.0170% on fresh cases, below one standard error there.

## Results

| Search | Cases | Wins | Mean change ± standard error | Max time |
|:--|--:|--:|--:|--:|
| Remove 15 to 50 agents and put them back | 25 | 15 | −0.0055% ± 0.0730% | 4.525 s |
| Assign 30 to 120 agents to free positions | 25 | 11 | −0.0150% ± 0.0729% | 4.472 s |
| Both with windows of nine | 25 | 15 | −0.0017% ± 0.0844% | 4.329 s |
| Rejoin at three to five cuts | 25 | 17 | +0.1685% ± 0.0714% | 4.330 s |
| Rejoin on fresh cases | 75 | 38 | +0.0170% ± 0.0376% | 4.339 s |
| Rejoin on all cases | 100 | 55 | +0.0549% ± 0.0338% | 4.339 s |
