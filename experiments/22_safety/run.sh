#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
here=experiments/22_safety out=scratch/22_safety
rm -rf "$out"
mkdir -p "$out/work" "$out/fail" scratch/bin
build() { g++-14 -std=c++20 -O2 -o "scratch/bin/$1" "$2" 2> >(grep -v 'overriding deployment version' >&2); }
build 22_solver solver/main.cpp
build gen_legal tools/gen_legal.cpp
[ -x scratch/bin/local_scorer ] || g++-14 -std=c++17 -O2 -o scratch/bin/local_scorer local_scorer.cpp
classes="small_brute:1700 loose:1000 random_tight:1500 smith_tight:1500 locopt_tight:1500 pinned:500 max_edges:500 degenerate:1000 format:500 n500:300"
for c in $classes; do
    for ((s = 1; s <= ${c##*:}; s++)); do echo "${c%%:*} $s"; done
done | uv run tools/locked.py xargs -P 8 -n 2 bash "$here/one.sh"
awk '{ n[$1]++; a[$1] += ($3 == "yes"); b[$1] += ($4 == "yes") }
     END { print "| class | instances | valid at 0.5 s | valid at 4.3 s |"; print "|:--|--:|--:|--:|"
           for (c in n) printf "| %s | %d | %d | %d |\n", c, n[c], a[c], b[c] }' "$out/results.txt"
