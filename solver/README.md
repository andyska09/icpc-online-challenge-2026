# Solvers

Three solvers to upload by hand. The numbers are mean points for each instance of the holdout
set (`scratch/instances/holdout`: 180 instances, 45 for each family). No experiment tunes on
that set. `uv run tools/solver_table.py` measures the table again.

| solver | what it is | gain | cost | risk | mixed | all | runs with 0 points | longest run | file size |
|:--|:--|--:|--:|--:|--:|--:|--:|--:|--:|
| `main.cpp` | simulated annealing with neighbour lists and chains of exchanges, from a greedy start order | 39.045 | 30.917 | 30.853 | 25.972 | 31.697 | 0 | 4.34 s | 30.8 KB |
| `second.cpp` | the same search from the first valid order | 39.015 | 30.873 | 30.819 | 25.956 | 31.666 | 0 | 4.33 s | 30.8 KB |
| `third.cpp` | the same search without the chains | 38.969 | 30.871 | 30.797 | 25.927 | 31.641 | 0 | 4.33 s | 22.1 KB |

- `main.cpp` has the highest mean. Experiment 10 accepted it: +0.034 points over `second.cpp` on the dev
  set, 2.8 standard errors, and +0.5 to +0.7 on three variants with pinned intervals.
- `second.cpp` is the solver of experiment 08: +0.028 points over `third.cpp` on the dev set, and +0.15
  to +0.51 on large instances without constraints.
- `third.cpp` is the solver of experiment 05. The judge gave it 891.239 on 2026-12-11.
- The judge's scores of `main.cpp` and `second.cpp` show which kind of test the judge has.

Leaders on the judge, mean points for each of the 25 preliminary tests, on 2026-12-11: place 1:
36.57, place 2: 36.56, place 3: 36.55, place 10: 36.52.
