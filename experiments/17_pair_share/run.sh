#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
screen() { bash tools/measure.sh screen experiments/17_pair_share/main.cpp "$@" | tail -9 | head -5; }
screen 17_off 300 12 1 1 0 3
screen 17_size3 300 12 1 1 300 3
screen 17_size4 300 12 1 1 1000 4
for name in size3 size4; do
    echo "== $name against off"
    uv run tools/compare.py scratch/runs/screen/17_off.tsv "scratch/runs/screen/17_$name.tsv" intervals
done
