#!/usr/bin/env bash
set -euo pipefail
out=scratch/55_reinsert
dir=experiments/55_reinsert
mkdir -p "$out" scratch/bin
for name in main test; do
    g++-14 -std=c++20 -O2 -Wall -Wextra -o "$out/$name" "$dir/$name.cpp"
done
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/local_scorer local_scorer.cpp
uv run tools/locked.py "$out/test" instances/small/00*.in
g++-14 -std=c++20 -O2 -Wall -Wextra -o "$out/cooling" experiments/54_cooling/main.cpp
uv run tools/evaluate.py "$out/cooling" instances/mirror2 "$out/base.tsv"
uv run tools/after_search.py "$out" "$out/base.tsv" 1 0 1 2
