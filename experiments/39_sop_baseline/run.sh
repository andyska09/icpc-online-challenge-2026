#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
here=experiments/39_sop_baseline
src=scratch/instances/plain
out=scratch/39_sop_baseline
mkdir -p "$out" scratch/bin
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/39_best solver/main.cpp 2> >(grep -v 'overriding deployment version' >&2)
if [[ ! -x $out/lkh/LKH ]]; then
    rm -rf "$out/lkh"
    cp -R research/code_sources/keldhelsgaun__LKH/release/LKH-3.0.15 "$out/lkh"
    make -C "$out/lkh" > "$out/lkh_build.log" 2>&1
fi
rm -rf "$out/arcs" "$out/lkh_runs"
mkdir -p "$out/arcs"
awk -F'\t' 'NR == 1 || (($4 == 300 || $4 == 500) && split($3, p, "-") == 4 && p[2] != "none" && p[3] == "full")' \
    "$src/manifest.tsv" > "$out/arcs/manifest.tsv"
tail -n +2 "$out/arcs/manifest.tsv" | cut -f1 | while read -r file; do
    uv run tools/strip.py arcs "$src/$file" "$out/arcs/$file"
done
uv run tools/evaluate.py scratch/bin/39_best "$out/arcs" "$out/ours.tsv"
uv run tools/evaluate.py scratch/bin/39_best "$out/arcs" "$out/ours_long.tsv" -- 30
uv run tools/locked.py uv run "$here/lkh.py" "$out/lkh/LKH" "$out/arcs" "$out/ours_long.tsv" "$out/lkh_runs" "$out/lkh.tsv"
uv run "$here/table.py" "$out/arcs/manifest.tsv" "$out/ours.tsv" "$out/ours_long.tsv" "$out/lkh.tsv"
