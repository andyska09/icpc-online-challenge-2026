# 62_local_heat

**Question:** Can short searches in overlapping parts of a finished order escape a local optimum?
**Setup:** The organizers' scorer compares the 100 final cooling orders on `mirror2` before and after 0.6 s of extra search.
**Test:** Three window lengths, each with a fresh temperature and rollback to the best order after each window.
**Runs:** `bash experiments/62_local_heat/run.sh`
**Answer:** Windows of 60 gained 0.045 points per case. All 300 orders were valid. This used extra time.

## Results

| Width | Wins in 100 | Change per instance ± standard error | Mean change on 28 chains | Mean change on 12 chains with 10% fixed |
|--:|--:|--:|--:|--:|
| 24 | 69 | +0.0197 ± 0.0027 | +0.0376 | +0.0536 |
| 60 | 71 | +0.0447 ± 0.0068 | +0.0731 | +0.0740 |
| 120 | 66 | +0.0420 ± 0.0100 | +0.0489 | +0.0601 |
