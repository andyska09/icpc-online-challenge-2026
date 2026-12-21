# 82_sparse

**Question:** Does a search that cuts weak links and discounts good links already in place gain points on sparse inputs?
**Setup:** The organizers' scorer compares the new solver with v74 on 48 fresh F1 cases and the eight original F1 cases at 4.3 seconds.
**Test:** One change to how the solver picks blocks and ranks neighbours, with a fixed amount of work on all other mirror cases.
**Runs:** `uv run --offline --with numpy experiments/82_sparse/run.py`
**Answer:** The new search won 45 of 48 fresh cases and gained 0.3390 points per case, but it lost 0.0243 on three high-risk development cases.

## Results

| Cases | Wins | Total change | Mean points per case ± standard error | Max time |
|:--|--:|--:|--:|--:|
| Fresh F1, first type | 24/24 | +1.2810% | +0.4442 ± 0.0381 | 4.337 s |
| Fresh F1, second type | 21/24 | +0.5063% | +0.2338 ± 0.0373 | 4.320 s |
| Fresh F1, both | 45/48 | +0.8385% | +0.3390 ± 0.0305 | 4.337 s |
| Original F1 | 8/8 | +0.7501% | +0.3037 ± 0.0428 | 4.318 s |
| High-risk development cases | 1/3 | −0.2105% | −0.0243 ± 0.0168 | 4.319 s |
| Other cases at fixed work | 469 identical | 0% | 0 | — |
