#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
hard="n500:301:1500 locopt_tight:1501:4000 pinned:501:1500"
bash tools/safety.sh solver/main.cpp 26_std_best
bash tools/safety.sh experiments/26_budget_repair/main.cpp 26_std_new
bash tools/safety.sh solver/main.cpp 26_hard_best "$hard"
bash tools/safety.sh experiments/26_budget_repair/main.cpp 26_hard_new "$hard"
uv run tools/check_solver.py experiments/26_budget_repair/main.cpp
bash tools/measure.sh confirm experiments/26_budget_repair/main.cpp 26_budget_repair
