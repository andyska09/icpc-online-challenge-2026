#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
uv run tools/check_solver.py experiments/21_pair_four/main.cpp
bash tools/measure.sh confirm experiments/21_pair_four/main.cpp 21_pair_four
bash tools/measure.sh confirm solver/main.cpp 21_best_again
uv run tools/compare.py scratch/runs/confirm/21_best_again.tsv scratch/runs/confirm/21_pair_four.tsv
