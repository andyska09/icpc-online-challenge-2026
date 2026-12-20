# 73_fast_sa_ablation

**Question:** Which SA core upgrade drives the +2.7% to +5.1% equal-time gains, and how much does fixing O(1) bitset pruning, protecting `cost_first` and `all_full`, and adding adaptive late Bucket VLSN gain across all 48 cases at 4.3 s?
**Setup:** The organizers' scorer compares five upgraded 4.3 s solver arms against fresh paired 4.3 s and 30 s v63 baselines on the 48 benchmark cases.
**Test:** Pure SA with O(1) bitset pruning, cross-barrier equal-length block swaps and pin-filtered pair windows; adding `min(penalty, pos_cost)` or raw position-aware lists (protected on `cost_first` and `all_full`); and adding adaptive late Bucket VLSN on top of each list mode.
**Runs:** `uv run experiments/73_fast_sa_ablation/run.py`
**Answer:** [Fast SA ablation](../fast_sa_ablation.md) `sa_swap` gained +0.23170%, pure SA `sa_lraw` gained +0.75811% (10/48 wins vs 30 s v63, +0.63986% on `block-chains-pinned-mid`), and `vlsn_lraw` gained +0.85915% (37/48 wins vs 4.3 s, 9/48 vs 30 s), with all 288 outputs valid.

## Results

| Method | Points on 48 | vs 4.3 s | vs 30 s | Paired mean ± SE | Wins vs 4.3 s / 30 s | Mean time | Max time |
|:--|--:|--:|--:|--:|--:|--:|--:|
| v63 at 4.3 s | 1697.234290 | — | −1.42259% | — | — | 4.324 s | 4.386 s |
| v63 at 30 s | 1721.727451 | +1.44312% | — | — | — | 30.260 s | 30.260 s |
| sa_swap | 1701.166818 | +0.23170% | −1.19419% | +0.1797%±0.1166% | 26 / 1 | 4.322 s | 4.406 s |
| sa_lmin | 1709.114185 | +0.69996% | −0.73259% | +0.5873%±0.1575% | 36 / 7 | 4.322 s | 4.386 s |
| sa_lraw | 1710.101252 | +0.75811% | −0.67526% | +0.6282%±0.1674% | 35 / 10 | 4.322 s | 4.365 s |
| vlsn_lmin | 1711.307313 | +0.82917% | −0.60521% | +0.6836%±0.1706% | 31 / 9 | 4.321 s | 4.338 s |
| vlsn_lraw | 1711.816083 | +0.85915% | −0.57566% | +0.7319%±0.1780% | 37 / 9 | 4.322 s | 4.392 s |
