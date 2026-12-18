#!/usr/bin/env bash
set -euo pipefail
out=scratch/63_selective
mkdir -p "$out" scratch/bin
bash experiments/54_cooling/run.sh
g++-14 -std=c++20 -O2 -Wall -Wextra -o "$out/solver" experiments/63_selective/main.cpp
for set in mirror2 dev; do
    uv run tools/evaluate.py "$out/solver" "instances/$set" "$out/$set.tsv"
    for base in 50_drag_moves 54_cooling; do
        uv run tools/compare.py "scratch/54_cooling/${base}_$set.tsv" "$out/$set.tsv" intervals
        grep -v -- '-none-full-' "scratch/54_cooling/${base}_$set.tsv" > "$out/active.tsv"
        uv run tools/compare.py "$out/active.tsv" "$out/$set.tsv"
    done
done
uv run tools/check_solver.py experiments/63_selective/main.cpp
for name in 50_drag_moves 63_selective; do
    g++-14 -std=c++20 -O2 -Wall -Wextra -include tools/fake_clock.hpp -o "$out/$name" "experiments/$name/main.cpp"
done
for file in instances/{dev,mirror2}/*-none-full-*.in; do
    old=$("$out/50_drag_moves" 0.004 < "$file")
    new=$("$out/63_selective" 0.004 < "$file")
    test -n "$old" && test "$old" = "$new" || exit 1
done
echo "Fixed work without constraints passed"
