# 84_link_value

**Question:** Can we improve other families by taking the existing link value into account?
**Setup:** The organizers' scorer compares solvers on the first seed of the 23 mirror3 tests outside F1 with a fresh v74 run at 4.3 seconds.
**Test:** Three ways to pick links, followed by a fresh comparison for any winner.
**Runs:** `uv run --offline experiments/84_link_value/run.py`
**Answer:** Weak links with list discounting won 71 of 92 cases outside F1 and gained 0.2439% in total, improving all five families.

## Results

| Search | Cases | Wins | Total change | Mean points per case ± standard error | Max time |
|:--|--:|--:|--:|--:|--:|
| Weak links and list discounting, screen | 23 | 17 | +0.1629% | +0.0628 ± 0.0257 | 4.320 s |
| Weak links only, screen | 23 | 18 | +0.1899% | +0.0732 ± 0.0246 | 4.320 s |
| List discounting only, screen | 23 | 14 | +0.0948% | +0.0366 ± 0.0244 | 4.331 s |
| Weak links and list discounting, fresh | 69 | 54 | +0.2709% | +0.1046 ± 0.0138 | 4.324 s |
| Weak links only, fresh | 69 | 51 | +0.1588% | +0.0613 ± 0.0156 | 4.325 s |
| Weak links and list discounting, all | 92 | 71 | +0.2439% | +0.0941 ± 0.0123 | 4.324 s |
| Weak links only, all | 92 | 69 | +0.1666% | +0.0643 ± 0.0131 | 4.325 s |

On all 92 cases, weak links with list discounting gained in F2 (4/8, +0.1589%), F3 (26/32, +0.2321%), F4 (15/24, +0.1589%), F5 (16/16, +0.5176%), and F6 (10/12, +0.2058%).
