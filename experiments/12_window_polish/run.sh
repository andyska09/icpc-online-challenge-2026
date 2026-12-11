#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
uv run tools/locked.py bash experiments/12_window_polish/test.sh | tail -1
screen() { bash tools/measure.sh screen experiments/12_window_polish/main.cpp "$@" | tail -12; }
screen 12_w0 300 12 1 1 0
screen 12_w6 300 12 1 1 6
screen 12_w8 300 12 1 1 8
screen 12_w10 300 12 1 1 10
for w in 6 8 10; do
    echo "== w$w against w0"
    uv run tools/compare.py scratch/runs/screen/12_w0.tsv "scratch/runs/screen/12_w$w.tsv"
    uv run tools/compare.py scratch/runs/screen/12_w0.tsv "scratch/runs/screen/12_w$w.tsv" intervals
done
