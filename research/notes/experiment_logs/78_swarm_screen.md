# 78_swarm_screen

**Question:** Which of the five earlier solvers improves on v74 on the first seed of each mirror3 test?
**Setup:** The organizers' scorer compares each order with the saved v74 score at 4.3 seconds on 25 cases.
**Test:** Five changes to the search, with a second pass on fresh seeds for promising changes.
**Runs:** `uv run --offline experiments/78_swarm_screen/run.py`
**Answer:** The best change gained 0.158% on the first 25 cases but lost 0.081% on the other 75, for a loss of 0.0215% overall.

## Results

| Search | Cases | Wins | Total change | Mean points per case ± standard error | Max time |
|:--|--:|--:|--:|--:|--:|
| Faster move checks | 25 | 8 | −0.2093% | −0.0810 ± 0.0295 | 4.333 s |
| Join with dependent agents | 25 | 9 | −0.0618% | −0.0239 ± 0.0258 | 4.363 s |
| Random walls and repair | 25 | 11 | +0.0272% | +0.0105 ± 0.0274 | 4.326 s |
| Fixed walls and windows of nine (p14) | 25 | 18 | +0.1581% | +0.0612 ± 0.0224 | 4.472 s |
| Two searches on small cases | 25 | 7 | −0.0489% | −0.0189 ± 0.0250 | 4.264 s |
| p14 on fresh cases | 75 | 31 | −0.0814% | −0.0315 ± 0.0177 | 4.350 s |
| p14 on all cases | 100 | 49 | −0.0215% | −0.0083 ± 0.0149 | 4.472 s |
