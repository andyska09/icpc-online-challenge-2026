# 71_bucket_vlsn

**Question:** Can Meet-in-the-Middle bucket cyclic exchanges of arbitrary cycle length gain 2% over short v63 and beat long v63 across all 48 cases?
**Setup:** The organizers' scorer compares bucket cyclic-exchange VLSN (both post-hoc from 4.3 s v63 and interleaved inside a 4.3 s search) with fresh v63 runs at 4.3 and 30 seconds on the 48 benchmark cases.
**Test:** Shifted partitions of bucket size up to 7 with exact Meet-in-the-Middle DP, Johnson potential shift, and Raney positive-prefix search for cycles of length 2 to 12, tested post-hoc and equal-time interleaved.
**Runs:** `uv run experiments/71_bucket_vlsn/run.py`
**Answer:** [Bucket VLSN](../bucket_vlsn.md) post-hoc gained +0.85461% over short v63 (42/48 wins, +4.43377% and +1.45048% above 30 s v63 on `uniform-none-mixed-edge`) and equal-time 4.3 s hybrid gained +0.19565% (33/48 wins), with all outputs valid.

## Results

| Method | Points on 48 | vs 4.3 s | vs 30 s | Wins vs 4.3 s / 30 s | Mean time | Max time |
|:--|--:|--:|--:|--:|--:|--:|
| v63 at 4.3 s | 1685.517099 | — | −2.056% | — | 4.325 s | 4.345 s |
| v63 at 30 s | 1720.897654 | +2.099% | — | — | 30.034 s | 30.034 s |
| post (no SA) | 1699.921761 | +0.85461% | −1.21889% | 42 / 3 | 2.880 s | 11.688 s |
| hybrid4 (4.3 s) | 1688.814852 | +0.19565% | −1.86431% | 33 / 0 | 4.324 s | 4.398 s |
