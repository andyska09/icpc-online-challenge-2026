# 39_sop_baseline

**Question:** With precedence and with only gain and risk, how far is the best solver from LKH-3?
**Setup:** LKH-3 orders the agents of the 20 instances of the family `plain` with precedence only and 300 or 500 agents, in a copy with all output lengths at 0, as a sequential ordering problem on the arc weights S / (Q + G) - 0.002 R, `solver/main.cpp` orders the same copies, and the organizers' scorer gives the points.
**Test:** the solver, three values (ours at 4.3 s, ours at 30 s, LKH-3), for each of 5 kinds and two sizes.
**Runs:** `bash experiments/39_sop_baseline/run.sh`
**Answer:** The best solver is ahead: LKH-3 in 60 s on one core gives 2.84 ± 0.59 % fewer points than the best solver at 30 s, from 0.58 % fewer (`uniform-pairs-full-edge`, N = 300) to 9.39 % fewer (`uniform-chains-full-edge`, N = 500), and fewer on each of the 20 instances, so LKH-3 shows no room on this part.

## Results

| kind | N | ours 4.3 s | ours 30 s | LKH-3 | LKH-3 minus ours 30 s in % |
|:--|--:|--:|--:|--:|--:|
| uniform-chains-full-edge | 300 | 81.0550 | 81.7688 | 78.4036 | -4.12 |
| uniform-chains-full-edge | 500 | 80.9214 | 81.4556 | 73.8119 | -9.39 |
| uniform-layers-full-edge | 300 | 87.8899 | 88.0883 | 87.4780 | -0.70 |
| uniform-layers-full-edge | 500 | 86.6847 | 87.1036 | 86.3523 | -0.86 |
| uniform-local-full-edge | 300 | 87.6195 | 88.3747 | 86.4336 | -2.20 |
| uniform-local-full-edge | 500 | 88.1225 | 88.8524 | 84.6912 | -4.68 |
| uniform-many-full-edge | 300 | 81.8493 | 82.1789 | 81.4343 | -0.91 |
| uniform-many-full-edge | 500 | 79.6194 | 80.3419 | 77.8766 | -3.07 |
| uniform-pairs-full-edge | 300 | 92.5124 | 92.6414 | 92.1066 | -0.58 |
| uniform-pairs-full-edge | 500 | 92.2909 | 92.4194 | 90.7038 | -1.86 |
| all, 20 instances | | 85.8565 | 86.3225 | 83.9292 | -2.84 ± 0.59 |
