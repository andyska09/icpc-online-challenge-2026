#!/usr/bin/env bash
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
