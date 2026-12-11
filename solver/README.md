# Solver

`main.cpp` is the solver to upload. The numbers are mean points for each instance of the holdout
set (`scratch/instances/holdout`: 180 instances, 45 for each family). No experiment tunes on
that set. `uv run tools/solver_table.py` measures the table again.

| solver | what it is | gain | cost | risk | mixed | all | runs with 0 points | longest run | file size |
|:--|:--|--:|--:|--:|--:|--:|--:|--:|--:|
| `main.cpp` | simulated annealing with neighbour lists and chains of exchanges, from a greedy start order | 39.045 | 30.917 | 30.853 | 25.972 | 31.697 | 0 | 4.34 s | 30.8 KB |

Leaders on the judge, mean points for each of the 25 preliminary tests, on 2026-12-11: place 1:
36.57, place 2: 36.56, place 3: 36.55, place 10: 36.52.
