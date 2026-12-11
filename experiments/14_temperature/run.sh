#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
for hot in 0.3 0.1 1.0; do
    for cold in 0.001 0.0003 0.003; do
        bash tools/measure.sh screen experiments/14_temperature/main.cpp "14_h${hot}_c${cold}" 300 12 1 1 "$hot" "$cold" | tail -9 | head -5
    done
done
for hot in 0.3 0.1 1.0; do
    for cold in 0.001 0.0003 0.003; do
        echo "== hot $hot cold $cold against hot 0.3 cold 0.001"
        uv run tools/compare.py scratch/runs/screen/14_h0.3_c0.001.tsv "scratch/runs/screen/14_h${hot}_c${cold}.tsv" intervals
    done
done
