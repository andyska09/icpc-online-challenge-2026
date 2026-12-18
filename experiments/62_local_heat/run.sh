#!/usr/bin/env bash
set -euo pipefail
out=scratch/62_local_heat
dir=experiments/62_local_heat
mkdir -p "$out" scratch/bin
g++-14 -std=c++20 -O2 -Wall -Wextra -o "$out/main" "$dir/main.cpp"
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/local_scorer local_scorer.cpp
g++-14 -std=c++20 -O2 -Wall -Wextra -o "$out/cooling" experiments/54_cooling/main.cpp
uv run tools/evaluate.py "$out/cooling" instances/mirror2 "$out/base.tsv"
uv run tools/after_search.py "$out" "$out/base.tsv" 0.6 24 60 120
