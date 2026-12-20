# 72_vlsn_sa_synergy

**Question:** Can late-scheduled alternating Bucket VLSN and upgraded cross-pin SA gain over 1–2% at equal 4.3 s time and approach or beat 30 s v63?
**Setup:** The organizers' scorer compares late-scheduled VLSN-SA, upgraded cross-pin SA plus VLSN (both at 4.3 s), and a 10 s post-hoc alternating VLSN-SA pass against fresh paired v63 runs at 4.3 and 30 seconds on the 48 benchmark cases.
**Test:** Late alternating VLSN-SA schedule alone, the same schedule plus early bitset pruning, pin-filtered pair windows, cross-pin equal-length block swaps and position-aware lists, and 10 s post-hoc alternating VLSN-SA.
**Runs:** `uv run experiments/72_vlsn_sa_synergy/run.py`
**Answer:** [VLSN-SA synergy](../vlsn_sa_synergy.md) `late_vlsn` gained +0.36654% at 4.3 s, `vlsn_fast_sa` gained +0.61983% (9/48 wins vs 30 s v63, beating 30 s on 3 entire families, held back by −2.67615% on `block-chains-pinned-mid`), and `iter_post` gained +0.85231% (44/48 wins), with all 192 outputs valid.

## Results

| Method | Points on 48 | vs 4.3 s | vs 30 s | Paired mean ± SE | Wins vs 4.3 s / 30 s | Mean time | Max time |
|:--|--:|--:|--:|--:|--:|--:|--:|
| v63 at 4.3 s | 1695.622554 | — | −1.541% | — | — | 4.326 s | 4.521 s |
| v63 at 30 s | 1722.152088 | +1.565% | — | — | — | 30.038 s | 30.038 s |
| late_vlsn (4.3 s) | 1701.837698 | +0.36654% | −1.17959% | +0.2869%±0.1928% | 28 / 3 | 4.324 s | 4.410 s |
| vlsn_fast_sa (4.3 s) | 1706.132593 | +0.61983% | −0.93020% | +0.4885%±0.2688% | 28 / 9 | 4.325 s | 4.404 s |
| iter_post (10 s) | 1710.074557 | +0.85231% | −0.70130% | +0.7221%±0.1862% | 44 / 5 | 3.464 s | 10.057 s |
