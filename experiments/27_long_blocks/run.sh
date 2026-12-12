#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/27_long_blocks
mkdir -p "$out" scratch/bin
g++-14 -std=c++20 -O2 -o scratch/bin/27_blocks experiments/27_long_blocks/main.cpp 2> >(grep -v 'overriding deployment version' >&2)
run() {
    local name=$1
    shift
    for set in plain dev; do
        uv run tools/evaluate.py scratch/bin/27_blocks "scratch/instances/$set" "$out/${name}_$set.tsv" --min-n 150 -- 2.0 300 12 1 1 "$@" > "$out/${name}_$set.log"
        [ "$name" = off ] || echo "$name on $set: $(uv run tools/compare.py "$out/off_$set.tsv" "$out/${name}_$set.tsv" | grep '^all')"
    done
}
run off 0
run share10 10 6
run share25 25 6
run share25_short 25 4
run share50 50 6
