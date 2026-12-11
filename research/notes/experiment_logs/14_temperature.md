# 14_temperature

**Question:** Which start and end temperature of the search give the most points?
**Setup:** `experiments/14_temperature/main.cpp` is the best solver with its two temperatures as arguments, it orders the 108 dev instances with N >= 200 at 2 s, and the organizers' scorer gives the points.
**Test:** the start temperature, three values, and the end temperature, three values.
**Runs:** `bash experiments/14_temperature/run.sh`
**Answer:** The values of the best solver stay (start 0.3, end 0.001): start 1.0 with end 0.003 gives +0.019 ± 0.009 in the screen but -0.002 ± 0.004 in the confirm pass on all 180 instances at 4.3 s, and a start of 0.1 loses 0.30 to 0.35 (1.75 on pinned intervals).

## Results

| start temperature | end temperature | gain | cost | risk | mixed | all | all minus start 0.3, end 0.001 ± standard error |
|:--|:--|--:|--:|--:|--:|--:|--:|
| 0.1 | 0.0003 | 34.932 | 31.755 | 29.588 | 26.062 | 30.584 | -0.347 ± 0.071 |
| 0.1 | 0.001 | 34.948 | 31.753 | 29.623 | 26.136 | 30.615 | -0.317 ± 0.069 |
| 0.1 | 0.003 | 34.982 | 31.759 | 29.644 | 26.137 | 30.631 | -0.301 ± 0.072 |
| 0.3 | 0.0003 | 35.124 | 32.254 | 29.823 | 26.460 | 30.915 | -0.016 ± 0.007 |
| 0.3 | 0.001 | 35.112 | 32.289 | 29.839 | 26.486 | 30.931 | |
| 0.3 | 0.003 | 35.132 | 32.299 | 29.862 | 26.493 | 30.947 | +0.015 ± 0.007 |
| 1.0 | 0.0003 | 35.115 | 32.322 | 29.837 | 26.459 | 30.933 | +0.002 ± 0.008 |
| 1.0 | 0.001 | 35.110 | 32.325 | 29.836 | 26.481 | 30.938 | +0.007 ± 0.009 |
| 1.0 | 0.003 | 35.156 | 32.317 | 29.856 | 26.474 | 30.951 | +0.019 ± 0.009 |
