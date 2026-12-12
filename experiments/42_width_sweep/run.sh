#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
here=experiments/42_width_sweep
src=scratch/instances/plain
out=scratch/42_width_sweep
set_dir=$out/set
mkdir -p scratch/bin
quiet() { grep -v 'overriding deployment version' >&2 || true; }
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/42_best solver/main.cpp 2> >(quiet)
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/42_exact experiments/09_narrow_exact/exact.cpp 2> >(quiet)
rm -rf "$set_dir"
mkdir -p "$set_dir"
head -1 "$src/manifest.tsv" > "$set_dir/manifest.tsv"
awk -F'\t' '$3 == "uniform-none-narrow-edge" { print $1, $7 }' "$src/manifest.tsv" | while read -r file seed; do
    uv run "$here/widen.py" "$src/$file" "$seed" "$set_dir" 0 2 5 10 20 40 80 160 full >> "$set_dir/manifest.tsv"
    for copy in "$set_dir"/*_"${file#*_*_}"; do
        report=$(scratch/bin/local_scorer "$copy" "$src/${file%.in}.hidden")
        [[ $report == "valid: yes"* ]] || { echo "the hidden order is invalid for $copy"; exit 1; }
    done
done
uv run tools/check_input.py "$set_dir"/*.in > "$out/check_input.log" || { grep FAIL "$out/check_input.log"; exit 1; }
uv run tools/evaluate.py scratch/bin/42_best "$set_dir" "$out/short.tsv"
uv run tools/evaluate.py scratch/bin/42_best "$set_dir" "$out/short_again.tsv"
uv run tools/evaluate.py scratch/bin/42_best "$set_dir" "$out/long.tsv" -- 30
uv run tools/locked.py uv run "$here/exact.py" scratch/bin/42_exact "$out/exact" "$out/exact.tsv" 120 6 \
    "$set_dir"/*-w0-*.in "$set_dir"/*-w2-*.in "$set_dir"/*-w5-*.in "$set_dir"/*-w10-*.in
uv run "$here/table.py" "$set_dir" "$out" | tee "$out/table.txt"
