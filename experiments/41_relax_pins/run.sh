#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/41_relax_pins
mkdir -p "$out" scratch/bin
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/41_relax experiments/41_relax_pins/main.cpp 2> >(grep -v 'overriding deployment version' >&2)
names=()
run() {
    local name=$1
    shift
    names+=("$name")
    for set in plain dev; do
        [ -f "$out/${name}_$set.tsv" ] && continue
        uv run tools/evaluate.py scratch/bin/41_relax "scratch/instances/$set" "$out/${name}_$set.tsv" --min-n 150 -- 2.0 300 12 1 1 1000 4 "$@" > "$out/${name}_$set.log"
        echo "$name on $set: $(grep -E '^(zero-point|longest)' "$out/${name}_$set.log" | tr '\n' ' ')"
    done
}
run off 0 0.03 0 0
run off2 0 0.03 0 0
for share in 30 50 70; do
    run "share${share}_hot0.03_width0" "$share" 0.03 0 0
done
for hot in 0.3 0.01; do
    run "share50_hot${hot}_width0" 50 "$hot" 0 0
done
for width in 8 1000000; do
    run "share50_hot0.03_width$width" 50 0.03 "$width" 0
done
run share50_hot0.03_width0_alone 50 0.03 0 1
pinned() { awk -F'\t' 'FNR == 1 && NR == 1 || FNR > 1 && $1 ~ /-(pinned|mixed)-/' "$@"; }
for set in plain dev; do
    awk -F'\t' 'BEGIN { OFS = "\t" } NR == FNR { if (FNR > 1) p[$1] = $5; next } FNR == 1 { print; next } { $5 = ($5 + p[$1]) / 2; print }' \
        "$out/off2_$set.tsv" "$out/off_$set.tsv" > "$out/offmean_$set.tsv"
done
pinned "$out/offmean_plain.tsv" "$out/offmean_dev.tsv" > "$out/offmean_pinned.tsv"
for name in "${names[@]:2}"; do
    for set in plain dev; do
        echo "$name on $set against the mean of off and off2: $(uv run tools/compare.py "$out/offmean_$set.tsv" "$out/${name}_$set.tsv" | grep '^all')"
    done
    pinned "$out/${name}_plain.tsv" "$out/${name}_dev.tsv" > "$out/${name}_pinned.tsv"
    echo "$name on the pinned and mixed instances of both sets: $(uv run tools/compare.py "$out/offmean_pinned.tsv" "$out/${name}_pinned.tsv" | grep '^all')"
done
