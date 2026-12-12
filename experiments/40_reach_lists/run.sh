#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
BIN=40_reach BASE="2.0 300 12 1 1 1000 4"
build "$BIN" experiments/40_reach_lists/main.cpp
build 40_count experiments/40_reach_lists/main.cpp -DCOUNT=1
for kind in uniform-chains-full-edge uniform-local-full-edge uniform-layers-full-edge uniform-none-pinned-edge uniform-none-mixed-edge uniform-none-full-edge; do
    for reach in 0 1 2 3; do echo "$(ls instances/plain/plain_${kind}_n500_*.in | head -1) $reach"; done
done | uv run tools/locked.py xargs -P 8 -L 1 sh -c \
    'scratch/bin/40_count 2.0 300 12 1 1 1000 4 "$1" 20 8 < "$0" 2>&1 >/dev/null | sed "s|^|$(basename "$0") reach $1 |"' > "$OUT/counts.txt"
sort "$OUT/counts.txt"
variants=(reach20 reach10 reach5 reach20_size12 keep2 loose)
sweep off 0 20 8
sweep reach20 1 20 8
sweep reach10 1 10 8
sweep reach5 1 5 8
sweep reach20_size12 1 20 12
sweep keep2 2 20 8
sweep off_again 0 20 8
sweep loose 3 20 8
mean_of off_mean off off_again
against off off_again
against off_mean "${variants[@]}"
for name in reach20 keep2 loose; do
    for set in plain dev; do
        for part in precedence intervals; do
            echo "$name on $set by $part:"
            uv run tools/compare.py "$OUT/off_mean_$set.tsv" "$OUT/${name}_$set.tsv" "$part"
        done
    done
done
uv run experiments/40_reach_lists/split.py "$OUT" off_again "${variants[@]}"
