# Solvers

Three solvers to upload by hand. The numbers are mean points for each instance of the holdout
set (`scratch/instances/holdout`: 180 instances, 45 for each family). No experiment tunes on
that set. `uv run tools/solver_table.py` measures the table again.

| solver | what it is | gain | cost | risk | mixed | all | runs with 0 points | longest run | file size |
|:--|:--|--:|--:|--:|--:|--:|--:|--:|--:|
| `main.cpp` | simulated annealing with neighbour lists and chains of exchanges | 39.011 | 30.872 | 30.829 | 25.941 | 31.663 | 0 | 4.34 s | 33.1 KB |
| `second.cpp` | the same search without the chains | 38.968 | 30.871 | 30.794 | 25.918 | 31.638 | 0 | 4.34 s | 25.5 KB |
| `third.cpp` | the plain search without lists | 38.777 | 30.837 | 30.626 | 25.821 | 31.515 | 0 | 4.32 s | 15.5 KB |

- `main.cpp` has the highest mean. Experiment 08 accepted it: +0.028 points over `second.cpp` on the dev
  set, 3.0 standard errors, and +0.15 to +0.51 on large instances without constraints.
- `second.cpp` is the solver of experiment 05. The judge gave it 891.239 on 2026-12-11.
- `third.cpp` differs in the method. It is the solver that experiment 04 checked.

Leaders on the judge, mean points for each of the 25 preliminary tests, on 2026-12-11: place 1:
36.57, place 2: 36.56, place 3: 36.55, place 10: 36.52.
