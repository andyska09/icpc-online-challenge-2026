#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/33_cycles
mkdir -p "$out" scratch/bin
g++-14 -std=c++20 -O2 -o scratch/bin/33_cycles experiments/33_cycles/main.cpp 2> >(grep -v 'overriding deployment version' >&2)
run() {
    local name=$1
    shift
    for set in plain dev; do
        uv run tools/evaluate.py scratch/bin/33_cycles "scratch/instances/$set" "$out/${name}_$set.tsv" --min-n 150 -- 2.0 300 12 1 1 1000 4 "$@" > "$out/${name}_$set.log"
        [ "$name" = one ] || echo "$name on $set: $(uv run tools/compare.py "$out/one_$set.tsv" "$out/${name}_$set.tsv" | grep '^all')"
    done
}
run one 1 0.1
run two_0.1 2 0.1
run two_0.03 2 0.03
run three_0.1 3 0.1
run two_0.3 2 0.3
