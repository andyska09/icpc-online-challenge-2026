#!/usr/bin/env bash
set -euo pipefail
out=scratch/54_cooling
mkdir -p "$out" scratch/bin
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/local_scorer local_scorer.cpp
for solver in 54_cooling 50_drag_moves; do
    g++-14 -std=c++20 -O2 -Wall -Wextra -o "$out/$solver" "experiments/$solver/main.cpp"
    for set in mirror2 dev; do
        uv run tools/evaluate.py "$out/$solver" "instances/$set" "$out/${solver}_$set.tsv"
    done
done
for set in mirror2 dev; do
    uv run tools/compare.py "$out/50_drag_moves_$set.tsv" "$out/54_cooling_$set.tsv"
done
