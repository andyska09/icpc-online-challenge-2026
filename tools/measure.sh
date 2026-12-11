#!/usr/bin/env bash
# Builds a solver, runs it on dev instances and compares it with the best solver.
# usage: bash tools/measure.sh screen|confirm FILE.cpp NAME [solver arguments after the time limit, screen only]
# screen:  the instances with N >= 200, with a time limit of 2 s.
# confirm: all instances, with the time limit of the file.
# The result goes to scratch/runs/<step>/NAME.tsv. The name `best` is the best solver.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
step="$1" file="$2" name="$3"
shift 3
case "$step" in
    screen) set -- --min-n 200 -- 2.0 "$@" ;;
    confirm) set -- ;;
    *) echo "the first argument is screen or confirm" >&2; exit 2 ;;
esac
mkdir -p "$root/scratch/bin" "$root/scratch/runs/$step"
g++-14 -std=c++20 -O2 -Wall -Wextra -o "$root/scratch/bin/$name" "$file" 2> >(grep -v 'overriding deployment version' >&2)
out="$root/scratch/runs/$step"
uv run "$root/tools/evaluate.py" "$root/scratch/bin/$name" "$root/scratch/instances/dev" "$out/$name.tsv" "$@"
if [ "$name" != best ] && [ -f "$out/best.tsv" ]; then
    echo "difference to the best solver:"
    uv run "$root/tools/compare.py" "$out/best.tsv" "$out/$name.tsv"
fi
