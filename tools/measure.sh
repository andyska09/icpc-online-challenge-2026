#!/usr/bin/env bash
source "$(dirname "$0")/lib.sh"
step="$1" file="$2" name="$3"
shift 3
case "$step" in
    screen) set -- --min-n 200 -- 2.0 "$@" ;;
    confirm) set -- ;;
    *) echo "the first argument is screen or confirm" >&2; exit 2 ;;
esac
out=scratch/runs/$step
mkdir -p "$out"
build "$name" "$file"
uv run tools/evaluate.py "scratch/bin/$name" instances/dev "$out/$name.tsv" "$@"
if [ "$name" != best ] && [ -f "$out/best.tsv" ]; then
    echo "difference to the best solver:"
    uv run tools/compare.py "$out/best.tsv" "$out/$name.tsv"
fi
