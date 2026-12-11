# 02_valid_order

**Question:** Does `solver/main.cpp` print a valid order for every legal instance, in less than 4.5 s?
**Setup:** `solver/main.cpp` orders 10,000 generated instances that each hide a valid order, and the organizers' scorer checks each output.
**Test:** the class of the instance, 10 values, and the build, 2 values: `g++-14 -O2` and `clang++` with the address and undefined-behaviour sanitizers.
**Runs:** `bash experiments/02_valid_order/run.sh`
**Answer:** No: it prints a valid order for 9,994 of 10,000 instances in at most 3.51 s (9,991 in a second run on a busy machine), and every miss has a budget equal to, or 1 above, a local optimum of Cost.

## Results

| class | instances | -O2 cases | -O2 valid | -O2 longest run (s) | sanitizer cases | sanitizer reports |
|:--|:--|--:|--:|--:|--:|--:|
| `small_brute` | N ≤ 8, random constraints, B = least valid Cost (brute force) or 1 above | 1,700 | 1,700 | 0.13 | 340 | 0 |
| `loose` | B = 10^15, or the hidden Cost times 1 to 3 | 1,000 | 1,000 | 0.24 | 200 | 0 |
| `random_tight` | hidden = a random valid order, B = its Cost or 1 above | 1,500 | 1,500 | 0.06 | 300 | 0 |
| `smith_tight` | hidden = the Smith order, B = its Cost or 1 above | 1,500 | 1,500 | 0.02 | 300 | 0 |
| `locopt_tight` | hidden = a local optimum of Cost, B = its Cost or 1 above | 1,500 | 1,496 | 3.51 | 300 | 0 |
| `pinned` | all agents, or 30 to 90 % of them, with an interval of width 1 | 500 | 500 | 3.15 | 100 | 0 |
| `max_edges` | M at the maximum for N | 500 | 500 | 0.02 | 100 | 0 |
| `degenerate` | O = 0, equal O/p, p and O at their limits, L0 = 1 or 200000, the largest Cost, Q/S/R all 0 or all at the maximum | 1,000 | 1,000 | 2.75 | 200 | 0 |
| `format` | tabs, `\r\n`, blank lines, no line break at the end | 500 | 500 | 1.95 | 100 | 0 |
| `n500` | N = 500 | 300 | 298 | 3.51 | 60 | 0 |
