#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
here=experiments/37_stuck_term
src=scratch/instances/plain
out=scratch/37_stuck_term
mkdir -p "$out" scratch/bin
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/37_best solver/main.cpp 2> >(grep -v 'overriding deployment version' >&2)
for set in full arcs cost; do
    rm -rf "${out:?}/$set"
    mkdir -p "$out/$set"
    awk -F'\t' 'NR == 1 || (($4 == 300 || $4 == 500) && $3 !~ /-none-full-/)' "$src/manifest.tsv" > "$out/$set/manifest.tsv"
done
tail -n +2 "$out/full/manifest.tsv" | cut -f1 | while read -r file; do
    ln -s "$PWD/$src/$file" "$out/full/$file"
    for mode in arcs cost; do
        uv run "$here/strip.py" "$mode" "$src/$file" "$out/$mode/$file"
        report=$(scratch/bin/local_scorer "$out/$mode/$file" "$src/${file%.in}.hidden")
        [[ $report == "valid: yes"* ]] || { echo "the hidden order is invalid for $out/$mode/$file"; exit 1; }
    done
done
uv run tools/check_input.py "$out"/arcs/*.in "$out"/cost/*.in > "$out/check_input.log" || { grep FAIL "$out/check_input.log"; exit 1; }
for set in full arcs cost; do
    uv run tools/evaluate.py scratch/bin/37_best "$out/$set" "$out/$set.tsv"
    uv run tools/evaluate.py scratch/bin/37_best "$out/$set" "$out/${set}_long.tsv" -- 30
done
uv run "$here/table.py" "$out/full/manifest.tsv" "$out"
