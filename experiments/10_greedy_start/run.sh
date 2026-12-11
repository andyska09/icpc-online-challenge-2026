#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
screen() { bash tools/measure.sh screen experiments/10_greedy_start/main.cpp "$@" | tail -12; }
screen 10_first 300 12 1 0
screen 10_greedy 300 12 1 1
uv run tools/compare.py scratch/runs/screen/10_first.tsv scratch/runs/screen/10_greedy.tsv
