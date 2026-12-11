# 20_judge_like

**Question:** On instances with the judge's range of points, what do the parts of the best solver give, and do the moves that we rejected gain?
**Setup:** `tools/make_instances.sh judge_like` writes 153 instances of the family `plain`, of the kinds that gave 22 to 50 points, variants of the best solver order their agents at 4.3 s, and the organizers' scorer gives the points.
**Test:** the variant of the solver, seven values.
**Runs:** `bash experiments/20_judge_like/run.sh`
**Answer:** The greedy start gives +0.067 ± 0.030 points for each instance and the chains give +0.052 ± 0.019, and one rejected move gains: pair windows of 4 give +0.060 ± 0.015 and windows of 3 give +0.045 ± 0.016, while the other temperatures give +0.021 ± 0.018 and the pair share that adapts gives +0.009 ± 0.016.

## Results

| variant | mean points | difference to the best solver | standard error |
|:--|--:|--:|--:|
| best solver | 42.034 | | |
| greedy start off | 41.967 | -0.067 | 0.030 |
| chains off | 41.983 | -0.052 | 0.019 |
| start temperature 1.0, end 0.003 | 42.055 | +0.021 | 0.018 |
| pair windows of 3, one move in 300 | 42.080 | +0.045 | 0.016 |
| pair windows of 4, one move in 1000 | 42.095 | +0.060 | 0.015 |
| pair windows of 4, share that adapts | 42.044 | +0.009 | 0.016 |
