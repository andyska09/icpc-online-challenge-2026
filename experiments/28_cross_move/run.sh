#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/28_cross_move
mkdir -p "$out" scratch/bin
quiet() { "$@" 2> >(grep -v 'overriding deployment version' >&2); }
quiet g++-14 -std=c++20 -O2 -o scratch/bin/28_check tools/check_moves.cpp -DSOLVER="\"$PWD/experiments/28_cross_move/main.cpp\""
scratch/bin/28_check cross 20000 7 scratch/instances/plain/plain_uniform-{none-pinned,none-mixed,layers-pinned,chains-full,many-mixed,none-wide,local-pinned,none-full}-*_n150_*.in
quiet g++-14 -std=c++20 -O2 -o scratch/bin/28_cross experiments/28_cross_move/main.cpp
run() {
    local name=$1
    shift
    for set in plain dev; do
        uv run tools/evaluate.py scratch/bin/28_cross "scratch/instances/$set" "$out/${name}_$set.tsv" --min-n 150 -- 2.0 300 12 1 1 "$@" > "$out/${name}_$set.log"
        [ "$name" = off ] || echo "$name on $set: $(uv run tools/compare.py "$out/off_$set.tsv" "$out/${name}_$set.tsv" | grep '^all')"
    done
}
run off 0
run share5 5 3 48
run share10 10 3 48
run share20 20 3 48
run share10_reach1 10 1 48
run share10_reach6 10 6 48
run share10_near16 10 3 16
