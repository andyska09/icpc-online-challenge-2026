# 83_unpinned

**Question:** Can we gain points when no agent has a fixed position by moving pairs between groups or rejoining four parts?
**Setup:** The organizers' scorer checks orders on mirror3 cases without fixed agents against v74 at 4.3 seconds.
**Test:** Two ways to move groups at equal time and five extra passes from the same order to isolate gains from moving pairs.
**Runs:** `uv run --offline experiments/83_unpinned/run.py`
**Answer:** New group boundaries gained less than one standard error, and moves with pairs added at most 0.0043% in extra time.

## Results

| Search | Cases | Wins | Mean change ± standard error | Time |
|:--|--:|--:|--:|--:|
| Shift group boundaries | 18 | 11 | +0.0395% ± 0.1144% | 4.3 s |
| Four cuts | 54 | 25 | −0.1155% ± 0.0637% | 4.3 s |
| Single agents from the same order | 18 | 0 | 0.0000% ± 0.0000% | +0.32 s |
| Pairs at 34%, flexible sizes | 18 | 3 | +0.0042% ± 0.0026% | +0.32 s |
| Pairs at 60%, flexible sizes | 18 | 4 | +0.0043% ± 0.0026% | +0.32 s |
| Pairs at 60%, fixed sizes | 18 | 3 | +0.0018% ± 0.0012% | +0.32 s |
| Alternate singles and pairs | 18 | 4 | +0.0043% ± 0.0026% | +0.32 s |
