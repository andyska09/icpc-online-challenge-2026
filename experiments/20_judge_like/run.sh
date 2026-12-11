#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
set_dir=scratch/instances/judge_like
out=scratch/20_judge_like
mkdir -p "$out" scratch/bin
[ -f "$set_dir/manifest.tsv" ] || bash tools/make_instances.sh judge_like
build() { g++-14 -std=c++20 -O2 -o "scratch/bin/$1" "$2" 2> >(grep -v 'overriding deployment version' >&2); }
build 20_best solver/main.cpp
build 20_hot experiments/14_temperature/main.cpp
build 20_pair experiments/16_pair_windows/main.cpp
build 20_share experiments/17_pair_share/main.cpp
run() {
    local name=$1 binary=$2
    shift 2
    uv run tools/evaluate.py "scratch/bin/$binary" "$set_dir" "$out/$name.tsv" -- "$@" > "$out/$name.log"
    grep -E "^(all|zero-point|longest)" "$out/$name.log" | tr '\n' ' '
    echo "$name"
    [ "$name" = best ] || uv run tools/compare.py "$out/best.tsv" "$out/$name.tsv" | tail -1 | sed "s/^all/$name against best/"
}
run best 20_best 4.3
run no_greedy 20_best 4.3 300 12 1 0
run no_chains 20_best 4.3 0
run hot 20_hot 4.3 300 12 1 1 1.0 0.003
run pair3 20_pair 4.3 300 12 1 1 300 3
run pair4 20_pair 4.3 300 12 1 1 1000 4
run share4 20_share 4.3 300 12 1 1 1000 4
