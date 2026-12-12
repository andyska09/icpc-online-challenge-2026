#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/31_best_cross
mkdir -p "$out" scratch/bin
quiet() { "$@" 2> >(grep -v 'overriding deployment version' >&2); }
quiet g++-14 -std=c++20 -O2 -o scratch/bin/31_cross experiments/31_best_cross/main.cpp
run() {
    local name=$1
    shift
    for set in plain dev; do
        uv run tools/evaluate.py scratch/bin/31_cross "scratch/instances/$set" "$out/${name}_$set.tsv" --min-n 150 -- 2.0 300 12 1 1 "$@" > "$out/${name}_$set.log"
        [ "$name" = off ] || echo "$name on $set: $(uv run tools/compare.py "$out/off_$set.tsv" "$out/${name}_$set.tsv" | grep '^all')"
    done
}
run off 1000 4 0 3
run every300 1000 4 300 3
run every300_reach1 1000 4 300 1
run every100 1000 4 100 3
run every1000 1000 4 1000 3
run every300_no_pairs 0 4 300 3
run every100_no_pairs 0 4 100 3
