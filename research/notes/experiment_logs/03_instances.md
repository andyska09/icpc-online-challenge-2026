# 03_instances

**Question:** Can we build test instances in four families, so that in `gain`, `cost` and `risk` the named log term moves the points at least 2 times more than each other term, and in `mixed` the three terms are within 2 times of each other?
**Setup:** `tools/gen.py` writes a dev set and a holdout set of 180 instances each, each with a valid hidden order, and for 1000 random valid orders of each instance we measure the spread (standard deviation) of ln(Q+G), Cost/B and 0.002·E, with the cost, gain and risk checked against the organizers' scorer.
**Test:** the family, four values; inside each family 9 variants (shape of S and R, precedence, intervals, budget) and 7 sizes.
**Runs:** `bash experiments/03_instances/run.sh`
**Answer:** Yes: the named term has 6.8 (gain), 5.0 (cost) and 4.8 (risk) times the spread of the largest other term, the three terms of `mixed` are within 1.1 times, and all 360 hidden orders are valid.

## Results

| family | instances per set | sizes | spread ln(Q+G) | spread Cost/B | spread 0.002·E | instances that pass alone | hidden points | random points | best random points |
|:--|--:|:--|--:|--:|--:|--:|--:|--:|--:|
| gain | 45 | 10-500 | 0.0360 | 0.0053 | 0.0032 | 90 / 90 | 25.1 | 25.0 | 27.9 |
| cost | 45 | 10-500 | 0.0051 | 0.0255 | 0.0029 | 90 / 90 | 24.5 | 20.6 | 22.9 |
| risk | 45 | 10-500 | 0.0013 | 0.0012 | 0.0063 | 90 / 90 | 25.4 | 25.3 | 25.8 |
| mixed | 45 | 10-500 | 0.0052 | 0.0057 | 0.0052 | 89 / 90 | 20.6 | 19.9 | 20.5 |
