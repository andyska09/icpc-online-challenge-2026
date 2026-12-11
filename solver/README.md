# Solvers

Three solvers to upload by hand. The numbers are mean points for each instance of the holdout
set (`scratch/instances/holdout`: 180 instances, 45 for each family). No experiment tunes on
that set. `uv run tools/solver_table.py` measures the table again.

| solver | what it is | gain | cost | risk | mixed | all | runs with 0 points | longest run | file size |
|:--|:--|--:|--:|--:|--:|--:|--:|--:|--:|
| `main.cpp` | simulated annealing with neighbour lists, and the lists count the cost of an arc | 38.966 | 30.872 | 30.791 | 25.918 | 31.637 | 0 | 4.33 s | 25.5 KB |
| `second.cpp` | the same search, but the lists do not count the cost | 38.946 | 30.859 | 30.789 | 25.922 | 31.629 | 0 | 4.33 s | 25.5 KB |
| `third.cpp` | the plain search without lists | 38.753 | 30.837 | 30.629 | 25.812 | 31.508 | 0 | 4.33 s | 15.5 KB |

- `main.cpp` has the highest mean. Experiment 05 accepted it: +0.121 points over the plain search
  on the dev set, 4.3 standard errors.
- `second.cpp` differs in one main setting. Its distance to `main.cpp` is inside the noise, so
  the judge can tell us if the cost penalty helps on the real tests.
- `third.cpp` differs in the method. It is the solver that experiment 04 checked.

Leaders on the judge, mean points for each of the 25 preliminary tests, on 2026-12-11: place 1:
36.57, place 2: 36.55, place 3: 36.55, place 10: 36.52.
