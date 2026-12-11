#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/24_blocked_moves
mkdir -p "$out" scratch/bin
g++-14 -std=c++20 -O2 -o scratch/bin/24_count experiments/24_blocked_moves/main.cpp 2> >(grep -v 'overriding deployment version' >&2)
ls scratch/instances/plain/*_n500_*.in | uv run tools/locked.py xargs -P 8 -I {} sh -c \
    'scratch/bin/24_count 2.0 < "$1" 2>&1 >/dev/null | sed "s|^|$(basename "$1") |"' sh {} > "$out/counts.txt"
uv run experiments/24_blocked_moves/table.py "$out/counts.txt"
