#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/40_reach_lists
src=experiments/40_reach_lists/main.cpp
mkdir -p "$out" scratch/bin
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/40_reach "$src" 2> >(grep -v 'overriding deployment version' >&2)
g++-14 -std=c++20 -O2 -Wall -Wextra -DCOUNT=1 -o scratch/bin/40_count "$src" 2> >(grep -v 'overriding deployment version' >&2)
for kind in uniform-chains-full-edge uniform-local-full-edge uniform-layers-full-edge uniform-none-pinned-edge uniform-none-mixed-edge uniform-none-full-edge; do
    for reach in 0 1 2 3; do echo "$(ls scratch/instances/plain/plain_${kind}_n500_*.in | head -1) $reach"; done
done | uv run tools/locked.py xargs -P 8 -L 1 sh -c \
    'scratch/bin/40_count 2.0 300 12 1 1 1000 4 "$1" 20 8 < "$0" 2>&1 >/dev/null | sed "s|^|$(basename "$0") reach $1 |"' > "$out/counts.txt"
sort "$out/counts.txt"
variants=(reach20 reach10 reach5 reach20_size12 keep2 loose)
run() {
    local name=$1
    shift
    for set in plain dev; do
        uv run tools/evaluate.py scratch/bin/40_reach "scratch/instances/$set" "$out/${name}_$set.tsv" --min-n 150 -- 2.0 300 12 1 1 1000 4 "$@" > "$out/${name}_$set.log"
        echo "$name on $set: $(grep -E '^(zero-point|longest)' "$out/${name}_$set.log" | tr '\n' ' ')"
    done
}
run off 0 20 8
run reach20 1 20 8
run reach10 1 10 8
run reach5 1 5 8
run reach20_size12 1 20 12
run keep2 2 20 8
run off_again 0 20 8
run loose 3 20 8
for set in plain dev; do
    uv run experiments/40_reach_lists/mean.py "$out/off_$set.tsv" "$out/off_again_$set.tsv" "$out/off_mean_$set.tsv"
    echo "off_again on $set: $(uv run tools/compare.py "$out/off_$set.tsv" "$out/off_again_$set.tsv" | grep '^all')"
    for name in "${variants[@]}"; do
        echo "$name on $set: $(uv run tools/compare.py "$out/off_mean_$set.tsv" "$out/${name}_$set.tsv" | grep '^all')"
    done
done
for name in reach20 keep2 loose; do
    for set in plain dev; do
        for part in precedence intervals; do
            echo "$name on $set by $part:"
            uv run tools/compare.py "$out/off_mean_$set.tsv" "$out/${name}_$set.tsv" "$part"
        done
    done
done
uv run experiments/40_reach_lists/split.py "$out" off_again "${variants[@]}"
