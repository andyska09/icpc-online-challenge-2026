# 54_cooling

**Question:** Does a slower drop in temperature early in the search add points?
**Setup:** The organizers' scorer compares the two schedules on all 180 dev instances and all 100 `mirror2` instances at 4.3 s.
**Test:** The speed of cooling, two schedules with the same start and end temperatures.
**Runs:** `bash experiments/54_cooling/run.sh`
**Answer:** Slower cooling gained 0.081 points per instance on `mirror2`. The gain on dev fell short of two standard errors.

## Results

| Set | Instances | Old mean | New mean | Change ± standard error | Wins |
|:--|--:|--:|--:|--:|--:|
| dev | 180 | 32.3371 | 32.3438 | +0.0067 ± 0.0037 | 69 |
| mirror2 | 100 | 35.8389 | 35.9200 | +0.0812 ± 0.0298 | 65 |
