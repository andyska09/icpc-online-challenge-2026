# 45_judge_clock

**Question:** Does a search that stops by processor time add points on the judge?
**Setup:** `solver/main.cpp` of this commit is the best solver with a clock that stops the search at 4.3 s of processor time or at 4.6 s of wall time, the user submits it, and the judge gives the points of the 25 preliminary tests.
**Test:** the clock, two values.
**Runs:** the user submits `solver/main.cpp` to the judge.
**Answer:** No: the judge gives 898.993 against 900.000 with the old clock, -0.040 ± 0.027 points for each test, though the judge shows processor time and its mean for a test rises from 3901 ms to 4198 ms, and the 9 tests with at least 300 ms more time change by -0.048 on average, so the difference is noise: three submissions of almost the same search give 899.478, 900.000 and 898.993.
**Judge:** 898.993 on the 25 preliminary tests, 2026-12-12

## Results

| clock | points of the judge | mean time of a test | tests with 4250 ms or more | time of test 16 |
|:--|--:|--:|--:|--:|
| wall time, stop at 4.3 s | 900.000 | 3901 ms | 3 | 1968 ms |
| processor time, stop at 4.3 s, or at 4.6 s of wall time | 898.993 | 4198 ms | 16 | 4328 ms |
