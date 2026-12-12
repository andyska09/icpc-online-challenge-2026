# 30_candidate

**Question:** Does the best solver with the new budget repair and with pair windows of 4 together pass the standard check and the confirm pass, and how many invalid orders does it print?
**Setup:** `experiments/30_candidate/main.cpp` is the best solver with both changes, it orders the agents of the 180 dev instances and of the 174 instances of the family `plain` at 4.3 s, the organizers' scorer gives the points, and `tools/safety.sh` runs it on 14,700 hard legal instances.
**Test:** the solver, two values: the best solver and the one with both changes.
**Runs:** `bash experiments/30_candidate/run.sh`
**Answer:** Yes: the standard check passes, the confirm pass gives +0.013 ± 0.003 points for each instance against a new run of the best solver (32.328 against 32.315, +0.016 ± 0.004 against its stored run) with all orders valid and the longest run at 4.320 s, the `plain` instances give +0.015 ± 0.012, and the order is invalid at 4.3 s for 9 of 14,700 hard instances, against 22.

## Results

| measure | best solver | solver with both changes |
|:--|--:|--:|
| mean points, 180 dev instances at 4.3 s | 32.315 | 32.328 |
| difference on the 174 `plain` instances at 4.3 s | | +0.015 ± 0.012 |
| invalid orders at 4.3 s, 10,000 standard hard instances | 6 | 2 |
| invalid orders at 4.3 s, 4,700 hard instances of new seeds | 16 | 7 |
| invalid orders at 0.5 s, all 14,700 | 36 | 16 |
