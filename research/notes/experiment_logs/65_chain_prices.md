# 65_chain_prices

**Question:** Does the gain over cooling on pinned chains depend on how we draw token prices?
**Setup:** The organizers' scorer compares the two solvers at 4.3 s on 24 fresh pairs of instances with 400 agents, 20 chains and 10% fixed agents.
**Test:** For each pair, draw prices evenly from 1 to 10,000 or evenly on a log scale. Set the budget to the cost of the same starting order.
**Runs:** `uv run experiments/65_chain_prices/run.py`
**Answer:** Version 63 gained over version 54 with both price distributions. All 96 orders were valid.

## Results

| Price scale | Wins in 24 | Change per instance ± standard error | Longest run |
|:--|--:|--:|--:|
| Log | 17 | +0.2008 ± 0.0555 | 4.321 s |
| Linear | 21 | +0.2362 ± 0.0372 | 4.318 s |
