# 77_mirror3

**Question:** Can we build a 100-instance benchmark (`instances/mirror3`) matching all 25 judge tests' probed features, and how much 30 s headroom does v74 have in each family `F1..F6`?
**Setup:** `tools/gen_mirror3.py` writes 4 fresh seeds for each of the 25 judge tests (`instances/mirror3`); `probe1`, `probe2`, `probe3` check the 25 seed-0 cases, and v63 (4.3 s), v74 (4.3 s), and v74 (30 s) run with the organizers' scorer.
**Test:** v63 vs v74 at 4.3 s on all 100 instances, and v74 at 30 s vs 4.3 s on the 25 seed-0 instances.
**Runs:** `uv run --offline --with numpy tools/gen_mirror3.py --out instances/mirror3 && uv run --offline experiments/77_mirror3/run.py`
**Answer:** Exact bucket match reached 25/25 on `M`, `W`, `A`, `C`, `X`, and `Y` (18/25 on `D`), with `smith` 483.52 vs 497.99 (−2.90%), `greedy` 820.28 vs 778.99 (+5.30%), `v74` 967.50 vs 901.38 (+7.34%), and `UB` 1202.5 vs 1000.0 (+20.25%); v74 beat v63 by +0.725% ± 0.058% at 4.3 s (max 4.517 s, all 225 valid), and 30 s beat 4.3 s by +0.611% ± 0.083% (largest in `F1` at +1.214% ± 0.176% and `F4` at +0.857% ± 0.222%).

## Results

| Family | Tests | n (4.3 s) | v74 vs v63 (4.3 s) | n (30 s) | v74 30 s vs 4.3 s |
|:--|:--|--:|--:|--:|--:|
| F1 | 10, 23 | 8 | +0.408% ± 0.324% | 2 | +1.214% ± 0.176% |
| F2 | 6, 19 | 8 | +0.904% ± 0.199% | 2 | +0.334% ± 0.066% |
| F3 | 1,2,4,11,14,15,17,24 | 32 | +0.708% ± 0.072% | 8 | +0.605% ± 0.089% |
| F4 | 3,7,9,16,20,22 | 24 | +0.889% ± 0.165% | 6 | +0.857% ± 0.222% |
| F5 | 5,12,18,25 | 16 | +0.623% ± 0.104% | 4 | +0.368% ± 0.128% |
| F6 | 8,13,21 | 12 | +0.671% ± 0.075% | 3 | +0.239% ± 0.031% |
| ALL | 1..25 | 100 | +0.725% ± 0.058% | 25 | +0.611% ± 0.083% |
