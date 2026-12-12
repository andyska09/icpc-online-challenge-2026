#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
BIN=44_combined SETS="instances/plain instances/dev instances/holdout instances/pins" MIN_N=0 BASE="4.3 300 12 1 1 1000 4"
build "$BIN" experiments/44_combined/main.cpp
[ -f instances/pins/manifest.tsv ] || bash tools/make_instances.sh pins
sweep off 0 0
sweep on 50 1
uv run experiments/44_combined/gates.py $SETS > "$OUT/gates.tsv"
uv run experiments/44_combined/table.py "$OUT"
