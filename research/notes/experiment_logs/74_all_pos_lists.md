# 74_all_pos_lists

**Question:** Does unlocking position-aware candidate lists on all 48 cases (including `all_full` DAGs and `cost_first` pinned chains) and gating late Bucket VLSN to `pins > 0` with an 80–85% Stage 1 share push equal-time 4.3 s gains above +1.0%?
**Setup:** The organizers' scorer compares four upgraded 4.3 s solver arms against fresh paired 4.3 s and 30 s v63 baselines on the 48 benchmark cases.
**Test:** Pure SA with raw position-aware lists on all cases, pure SA with hybrid position-aware lists (`min` on `cost_first`, `raw` elsewhere), and pinned-only (`pins > 0`) late Bucket VLSN at 85% and 80% Stage 1 share.
**Runs:** `uv run experiments/74_all_pos_lists/run.py`
**Answer:** [All-cases position-aware lists](../all_pos_lists.md) `sa_all_hyb` gained +0.91533%, `vlsn85_raw` gained +0.97774% (19/48 wins vs 30 s), and `vlsn80_hyb` gained +1.00971% (39/48 wins vs 4.3 s, 15/48 vs 30 s, all 13 families positive, max 4.332 s), with all 240 outputs valid.
**Judge:** 901.383 on the [25 preliminary tests](../../../experiments/18_judge_match/judge_74.txt), 2026-12-20. Commit `19bd1ed` beat v63 by 0.506 points on the scoreboard. Before rounding, tests 10, 17 and 23 gave 0.469 of the 0.504 extra points.

## Results

| Method | Points on 48 | vs 4.3 s | vs 30 s | Paired mean ± SE | Wins vs 4.3 s / 30 s | Mean time | Max time |
|:--|--:|--:|--:|--:|--:|--:|--:|
| v63 at 4.3 s | 1698.422553 | — | −1.36012% | — | — | 4.324 s | 4.505 s |
| v63 at 30 s | 1721.841591 | +1.37887% | — | — | — | 30.025 s | 30.025 s |
| sa_all_raw | 1710.837638 | +0.73098% | −0.63908% | +0.7668%±0.2068% | 43 / 14 | 4.324 s | 4.529 s |
| sa_all_hyb | 1713.968737 | +0.91533% | −0.45723% | +0.8673%±0.1372% | 37 / 14 | 4.325 s | 4.435 s |
| vlsn85_raw | 1715.028783 | +0.97774% | −0.39567% | +0.9086%±0.1888% | 40 / 19 | 4.322 s | 4.413 s |
| vlsn80_hyb | 1715.571614 | +1.00971% | −0.36414% | +0.9412%±0.1627% | 39 / 15 | 4.321 s | 4.332 s |
