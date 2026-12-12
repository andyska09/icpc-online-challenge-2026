#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/32_pair_tune
mkdir -p "$out" scratch/bin
g++-14 -std=c++20 -O2 -o scratch/bin/32_best solver/main.cpp 2> >(grep -v 'overriding deployment version' >&2)
run() {
    local name=$1
    shift
    for set in plain dev; do
        uv run tools/evaluate.py scratch/bin/32_best "scratch/instances/$set" "$out/${name}_$set.tsv" --min-n 150 -- 2.0 300 12 1 1 "$@" > "$out/${name}_$set.log"
        [ "$name" = every1000_size4 ] || echo "$name on $set: $(uv run tools/compare.py "$out/every1000_size4_$set.tsv" "$out/${name}_$set.tsv" | grep '^all')"
    done
}
run every1000_size4 1000 4
run off 0 4
run every300_size4 300 4
run every500_size4 500 4
run every2000_size4 2000 4
run every300_size3 300 3
run every1000_size3 1000 3
