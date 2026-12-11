#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
bash experiments/16_pair_windows/test.sh | tail -1
screen() { bash tools/measure.sh screen experiments/16_pair_windows/main.cpp "$@" | tail -9 | head -5; }
screen 16_off 300 12 1 1 0 3
screen 16_s3_e300 300 12 1 1 300 3
screen 16_s3_e1000 300 12 1 1 1000 3
screen 16_s4_e1000 300 12 1 1 1000 4
screen 16_s4_e3000 300 12 1 1 3000 4
for name in s3_e300 s3_e1000 s4_e1000 s4_e3000; do
    echo "== $name against off"
    uv run tools/compare.py scratch/runs/screen/16_off.tsv "scratch/runs/screen/16_$name.tsv" intervals
done
