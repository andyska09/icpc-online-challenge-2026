# 11_symmetric

**Question:** How many points does the best solver lose against LKH-3 when S and R are symmetric, and how many when they are not?
**Setup:** `experiments/11_symmetric/gen.py` writes instances without constraints and with O = 0, so only the arcs count, with uniform S and R; `solver/main.cpp` orders them in 4.3 s, LKH-3 (`experiments/11_symmetric/lkh_arcs.py`) orders them on the arcs, and the organizers' scorer gives the points.
**Test:** the matrices, two values (symmetric or not), and N, three values.
**Runs:** `bash experiments/11_symmetric/run.sh`
**Answer:** Little in both cases: 0.08 to 0.18 points of 93 with symmetric matrices (N = 100 to 500), and 0.02 to 0.08 of 94 without symmetry.

## Results

| matrices | N | best solver | LKH-3 | LKH-3 minus best solver |
|:--|--:|--:|--:|--:|
| not symmetric | 100 | 94.6333 | 94.6528 | +0.0195 |
| not symmetric | 200 | 94.0577 | 94.1229 | +0.0652 |
| not symmetric | 500 | 94.1792 | 94.2594 | +0.0802 |
| symmetric | 100 | 93.2248 | 93.3031 | +0.0783 |
| symmetric | 200 | 93.6182 | 93.7466 | +0.1284 |
| symmetric | 500 | 93.5245 | 93.7089 | +0.1844 |
