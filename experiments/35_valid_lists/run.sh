#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/35_valid_lists
mkdir -p "$out" scratch/bin
g++-14 -std=c++20 -O2 -o scratch/bin/35_lists experiments/35_valid_lists/main.cpp 2> >(grep -v 'overriding deployment version' >&2)
run() {
    local name=$1
    shift
    for set in plain dev; do
        uv run tools/evaluate.py scratch/bin/35_lists "scratch/instances/$set" "$out/${name}_$set.tsv" --min-n 150 -- 2.0 300 12 1 1 1000 4 "$@" > "$out/${name}_$set.log"
        echo "$name on $set: $(grep -E '^zero-point' "$out/${name}_$set.log") $([ "$name" = off ] || uv run tools/compare.py "$out/off_$set.tsv" "$out/${name}_$set.tsv" | grep '^all')"
    done
}
run off 0
run share30 30
run share60 60
run share100 100
