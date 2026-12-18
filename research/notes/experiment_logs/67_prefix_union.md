# 67_prefix_union

**Question:** Can we keep the useful parts of assignment repairs by choosing between two orders at every step?

**Setup:** On the same 48 cases, the organizers' scorer checks children of 4.3-second v63 and another order against v63 at both times.

**Test:** Take the first unused agent of either order, from the left or right, and bound the possible gain over the better feasible parent for three sources of the second order.

**Runs:** `uv run experiments/66_assignment/run.py && uv run experiments/67_prefix_union/run.py`

**Answer:** The [one-pass bound](../prefix_union.md) limits the gain from the 24 priced repairs to 0.00902% on these cases, and all 144 outputs were valid.

## Results

| Other order | Wins over best parent | Total points | Change vs best parent | Upper bound on change | Change vs 30 s |
|:--|--:|--:|--:|--:|--:|
| Unpriced repair | 1/48 | 1699.1548 | +0.000136% | +0.000137% | −1.385% |
| Any of 24 priced repairs | 13/48 | 1699.3053 | +0.008999% | +0.009017% | −1.376% |
| v63 at 30 s | 1/48 | 1723.0160 | +0.000086% | +0.000087% | +0.000086% |
| Any priced repair on pinned chains | 3/12 | 386.2914 | +0.016878% | +0.016919% | −1.485% |
