#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
bash experiments/08_chains/test.sh | tail -1
screen() { bash tools/measure.sh screen experiments/08_chains/main.cpp "$@" | tail -12; }
screen 08_off 0 12 0
screen 08_depth1 300 1 0
screen 08_depth6 300 6 0
screen 08_depth12 300 12 0
screen 08_every100 100 12 0
screen 08_adapt 300 12 1
for name in depth1 depth6 depth12 every100 adapt; do
    echo "== $name against off"
    uv run tools/compare.py scratch/runs/screen/08_off.tsv "scratch/runs/screen/08_$name.tsv"
done
