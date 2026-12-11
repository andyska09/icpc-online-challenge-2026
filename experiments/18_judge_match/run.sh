#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
here="$root/experiments/18_judge_match"
out="$root/scratch/18_judge_match"
mkdir -p "$out"
git -C "$root" show 7df2c9c:solver/main.cpp > "$out/old.cpp"
bash "$root/tools/measure.sh" confirm "$out/old.cpp" 18_old
uv run "$here/match.py" "$here/judge_old.txt" "$here/judge_best.txt" "$root/scratch/runs/confirm/18_old.tsv" "$root/scratch/runs/confirm/best.tsv"
