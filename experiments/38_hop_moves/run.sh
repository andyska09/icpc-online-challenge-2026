#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/38_hop_moves
mkdir -p "$out" scratch/bin
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/38_hop experiments/38_hop_moves/main.cpp 2> >(grep -v 'overriding deployment version' >&2)
names=()
run() {
    local name=$1
    shift
    names+=("$name")
    for set in plain dev; do
        [ -f "$out/${name}_$set.tsv" ] && continue
        uv run tools/evaluate.py scratch/bin/38_hop "scratch/instances/$set" "$out/${name}_$set.tsv" --min-n 150 -- 2.0 300 12 1 1 1000 4 "$@" > "$out/${name}_$set.log"
        echo "$name on $set: $(grep -E '^(zero-point|longest)' "$out/${name}_$set.log" | tr '\n' ' ')"
    done
}
run off 0 0 4 0
run off2 0 0 4 0
for mode in pins:0 all:1; do
    for share in 10 30 60; do
        run "${mode%:*}$share" "$share" "${mode#*:}" 4 0
    done
done
for share in 30 60; do
    run "guided$share" "$share" 1 4 1
done
for set in plain dev; do
    awk -F'\t' 'BEGIN { OFS = "\t" } NR == FNR { if (FNR > 1) p[$1] = $5; next } FNR == 1 { print; next } { $5 = ($5 + p[$1]) / 2; print }' \
        "$out/off2_$set.tsv" "$out/off_$set.tsv" > "$out/offmean_$set.tsv"
    for name in "${names[@]:2}"; do
        echo "$name on $set against the mean of off and off2: $(uv run tools/compare.py "$out/offmean_$set.tsv" "$out/${name}_$set.tsv" | grep '^all')"
    done
done
