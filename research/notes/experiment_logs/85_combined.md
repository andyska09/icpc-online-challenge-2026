# 85_combined

**Question:** Can we add flexible exchanges to a search that picks weak links and still gain on all six families?
**Setup:** The organizers' scorer compares orders with a new run of v74 at 4.3 seconds on three sets of 100 mirror cases.
**Test:** Use both changes except on sparse inputs, where the solver uses only weak links and new list scores. Keep the old search if the mean risk reaches 0.8.
**Runs:** `uv run --offline experiments/85_combined/run.py`
**Answer:** This solver gained 0.2154% on mirror3 but lost 0.0453% on mirror, so we did not promote it. List discounting stayed off outside F1 and frequent exchanges hurt F4 and mirror chains.

## Results

| Set | Cases | Wins | Total change | Mean points per case ± standard error | Max time |
|:--|--:|--:|--:|--:|--:|
| mirror3 | 100 | 66 | +0.2154% | +0.0835 ± 0.0152 | 4.322 s |
| mirror2 | 100 | 51 | +0.0296% | +0.0107 ± 0.0220 | 4.324 s |
| mirror | 100 | 41 | −0.0453% | −0.0168 ± 0.0170 | 4.324 s |

On mirror3, the family totals were F1 (8/8, +0.8661%), F2 (6/8, +0.3346%), F3 (20/32, +0.1605%), F4 (11/24, −0.0002%), F5 (15/16, +0.3979%), and F6 (6/12, +0.0310%).
