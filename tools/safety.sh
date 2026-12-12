#!/usr/bin/env bash
if [ $# -lt 2 ]; then
    echo "usage: bash tools/safety.sh SOLVER_CPP NAME [CLASSES]" >&2
    echo "Runs the solver on 10,000 legal instances at 0.5 s, and again at its own time limit where the order is invalid." >&2
    echo "CLASSES is a list of class:first_seed:last_seed. Without it, the 10,000 standard instances run." >&2
    echo "Writes scratch/NAME/results.txt, keeps the failed instances in scratch/NAME/fail, and prints one table." >&2
    exit 2
fi
source "$(dirname "$0")/lib.sh"
source=$1 name=$2 out=scratch/$2
rm -rf "$out"
mkdir -p "$out/work" "$out/fail"
build "$name" "$source"
build gen_legal tools/gen_legal.cpp
classes=${3:-small_brute:1:1700 loose:1:1000 random_tight:1:1500 smith_tight:1:1500 locopt_tight:1:1500 pinned:1:500 max_edges:1:500 degenerate:1:1000 format:1:500 n500:1:300}
for c in $classes; do
    IFS=: read -r cls first last <<< "$c"
    for ((s = first; s <= last; s++)); do echo "$cls $s"; done
done | uv run tools/locked.py xargs -P 8 -n 2 bash tools/safety_one.sh "$name"
awk '{ n[$1]++; a[$1] += ($3 == "yes"); b[$1] += ($4 == "yes") }
     END { print "| class | instances | valid at 0.5 s | valid at the full time |"; print "|:--|--:|--:|--:|"
           for (c in n) printf "| %s | %d | %d | %d |\n", c, n[c], a[c], b[c] }' "$out/results.txt"
