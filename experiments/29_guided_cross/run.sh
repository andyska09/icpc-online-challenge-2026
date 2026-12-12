#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/29_guided_cross
mkdir -p "$out" scratch/bin
quiet() { "$@" 2> >(grep -v 'overriding deployment version' >&2); }
quiet g++-14 -std=c++20 -O2 -o scratch/bin/29_check tools/check_moves.cpp -DSOLVER="\"$PWD/experiments/29_guided_cross/main.cpp\""
scratch/bin/29_check cross 20000 7 scratch/instances/plain/plain_uniform-{none-pinned,none-mixed,layers-pinned,chains-full,many-mixed,none-wide,local-pinned,none-full}-*_n150_*.in
quiet g++-14 -std=c++20 -O2 -o scratch/bin/29_cross experiments/29_guided_cross/main.cpp
run() {
    local name=$1
    shift
    for set in plain dev; do
        uv run tools/evaluate.py scratch/bin/29_cross "scratch/instances/$set" "$out/${name}_$set.tsv" --min-n 150 -- 2.0 300 12 1 1 "$@" > "$out/${name}_$set.log"
        [ "$name" = off ] || echo "$name on $set: $(uv run tools/compare.py "$out/off_$set.tsv" "$out/${name}_$set.tsv" | grep '^all')"
    done
}
run off 0
run every100 100 3
run every300 300 3
run every1000 1000 3
run every300_reach5 300 5
run every300_reach1 300 1
