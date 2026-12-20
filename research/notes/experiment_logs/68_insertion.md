# 68_insertion

**Question:** Can we gain 2% by rebuilding large parts of a good order around strong distant joins?

**Setup:** The organizers' scorer compares repaired orders with fresh v63 runs at 4.3 and 30 seconds on 36 large `judge_like` cases and 12 pinned chains from `mirror2`.

**Test:** At three widths and three removal shares, count distant joins that still fit and actual changes after repeated repairs from short v63.

**Runs:** `uv run experiments/68_insertion/run.py`

**Answer:** [Width 12](../insertion.md) gained 0.29947% over short v63 and lost 0.97535% to long v63, with all 144 repairs valid.

## Results

| Method | Points on 48 | vs 4.3 s | vs 30 s | Wins vs 30 s | Mean extra time | Longest extra time |
|:--|--:|--:|--:|--:|--:|--:|
| v63 at 4.3 s | 1701.8500 | — | −1.271% | — | — | — |
| v63 at 30 s | 1723.7592 | +1.287% | — | — | — | — |
| Width 8 | 1705.4225 | +0.20992% | −1.06376% | 0 | 25.724 s | 25.739 s |
| Width 12 | 1706.9465 | +0.29947% | −0.97535% | 1 | 25.767 s | 25.865 s |
| Width 16 | 1705.9529 | +0.24108% | −1.03299% | 1 | 26.400 s | 27.670 s |
