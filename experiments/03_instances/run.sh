#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."

[ -x scratch/bin/local_scorer ] || g++-14 -std=c++17 -O2 -o scratch/bin/local_scorer local_scorer.cpp 2>&1 \
    | { grep -v 'overriding deployment version' || true; }
bash tools/make_instances.sh

uv run tools/check_input.py scratch/instances/{dev,holdout}/*.in > scratch/03_instances/check_input.txt \
    || { grep FAIL scratch/03_instances/check_input.txt; exit 1; }
echo "check_input: $(grep -c '^ok' scratch/03_instances/check_input.txt) files ok"

uv run experiments/03_instances/analyze.py scratch/instances/dev scratch/instances/holdout
