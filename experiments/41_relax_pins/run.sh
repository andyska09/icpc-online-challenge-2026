#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
BIN=41_relax BASE="2.0 300 12 1 1 1000 4"
build "$BIN" experiments/41_relax_pins/main.cpp
names="share30_hot0.03_width0 share50_hot0.03_width0 share70_hot0.03_width0 share50_hot0.3_width0 share50_hot0.01_width0
       share50_hot0.03_width8 share50_hot0.03_width1000000 share50_hot0.03_width0_alone"
sweep off 0 0.03 0 0
sweep off2 0 0.03 0 0
for share in 30 50 70; do
    sweep "share${share}_hot0.03_width0" "$share" 0.03 0 0
done
for hot in 0.3 0.01; do
    sweep "share50_hot${hot}_width0" 50 "$hot" 0 0
done
for width in 8 1000000; do
    sweep "share50_hot0.03_width$width" 50 0.03 "$width" 0
done
sweep share50_hot0.03_width0_alone 50 0.03 0 1
mean_of offmean off off2
against offmean $names
pinned() { awk -F'\t' 'FNR == 1 && NR == 1 || FNR > 1 && $1 ~ /-(pinned|mixed)-/' "$@"; }
pinned "$OUT/offmean_plain.tsv" "$OUT/offmean_dev.tsv" > "$OUT/offmean_pinned.tsv"
for name in $names; do
    pinned "$OUT/${name}_plain.tsv" "$OUT/${name}_dev.tsv" > "$OUT/${name}_pinned.tsv"
    echo "$name on the pinned and mixed instances of both sets: $(uv run tools/compare.py "$OUT/offmean_pinned.tsv" "$OUT/${name}_pinned.tsv" | grep '^all')"
done
