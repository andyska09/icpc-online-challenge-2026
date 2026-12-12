#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
dir=scratch/11_symmetric/inst
mkdir -p "$dir" scratch/bin
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/11_best solver/main.cpp 2> >(grep -v 'overriding deployment version' >&2)
points() { scratch/bin/local_scorer "$1" "$2" | sed -n 's/^points: //p'; }
gain() { scratch/bin/local_scorer "$1" "$2" | sed -n 's/^gain: //p'; }
printf 'matrices\tN\tbest solver\tLKH-3\tLKH-3 minus best solver\n'
for kind in asym sym; do
    for n in 100 200 500; do
        f="$dir/${kind}_$n"
        uv run experiments/11_symmetric/gen.py "$n" "$n" "$kind" "$f.in"
        uv run tools/locked.py scratch/bin/11_best 4.3 < "$f.in" > "$f.out"
        uv run tools/locked.py uv run --with elkai experiments/11_symmetric/lkh_arcs.py "$f.in" "$(gain "$f.in" "$f.out")" > "$f.lkh"
        ours=$(points "$f.in" "$f.out") lkh=$(points "$f.in" "$f.lkh")
        printf '%s\t%s\t%.4f\t%.4f\t%+.4f\n' "$kind" "$n" "$ours" "$lkh" "$(echo "$lkh - $ours" | bc -l)"
    done
done
