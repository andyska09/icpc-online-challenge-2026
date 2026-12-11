#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/25_loss_by_term
mkdir -p "$out" scratch/bin
g++-14 -std=c++20 -O2 -o scratch/bin/bound tools/bound.cpp 2> >(grep -v 'overriding deployment version' >&2)
uv run tools/locked.py bash experiments/25_loss_by_term/bounds.sh > "$out/bounds.txt"
uv run experiments/25_loss_by_term/loss.py scratch/instances/plain/manifest.tsv scratch/19_plain_kinds/best.tsv "$out/bounds.txt"
