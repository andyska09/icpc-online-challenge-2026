# 10_greedy_start

**Question:** Does a greedy start order add points to the best solver?
**Setup:** `experiments/10_greedy_start/main.cpp` is the best solver with a greedy first order (each position takes the agent with the best arc less its extra cost), it orders the 108 dev instances with N >= 200 at 2 s, and the organizers' scorer gives the points.
**Test:** the start order, two values.
**Runs:** `bash experiments/10_greedy_start/run.sh`
**Answer:** Yes: +0.083 ± 0.024 points for each instance in the screen and +0.034 ± 0.012 in the confirm pass on all 180 instances at 4.3 s (32.312 against 32.278), with +0.48 to +0.69 on three variants with pinned intervals and at most -0.05 on each other variant.

## Results

| start order | gain | cost | risk | mixed | all | all minus first valid order ± standard error |
|:--|--:|--:|--:|--:|--:|--:|
| first valid order | 35.064 | 32.211 | 29.751 | 26.423 | 30.862 | |
| greedy order | 35.153 | 32.296 | 29.849 | 26.485 | 30.946 | +0.083 ± 0.024 |
