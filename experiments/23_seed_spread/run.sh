#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
set_dir=scratch/instances/plain
out=scratch/23_seed_spread
mkdir -p "$out" scratch/bin
g++-14 -std=c++20 -O2 -o scratch/bin/23_seed experiments/23_seed_spread/main.cpp 2> >(grep -v 'overriding deployment version' >&2)
for seed in 1 2 3 4 5; do
    uv run tools/evaluate.py scratch/bin/23_seed "$set_dir" "$out/seed_$seed.tsv" -- 4.3 300 12 1 1 "$seed" > "$out/seed_$seed.log"
done
uv run experiments/23_seed_spread/spread.py "$set_dir/manifest.tsv" scratch/19_plain_kinds/long.tsv "$out"/seed_*.tsv
