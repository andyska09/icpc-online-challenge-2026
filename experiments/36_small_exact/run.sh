#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
here=experiments/36_small_exact
out=scratch/36_small_exact
set_dir=$out/instances
jobs=3
build 36_exact "$here/exact.cpp"
build 36_brute tools/brute.cpp
build 36_best solver/main.cpp

rm -rf "$out/exact" "$out/brute" "$out/solver" "$out/solver.tsv"
mkdir -p "$out/exact" "$out/brute"
seed=36000
for kind in $PLAIN_KINDS; do
    for n in 10 15 20; do
        for copy in 1 2 3; do
            echo "plain $kind $n $seed"
            seed=$((seed + 1))
        done
    done
done | bash tools/write_set.sh "$set_dir"
names=$(tail -n +2 "$set_dir/manifest.tsv" | cut -f1 | sed 's/\.in$//')

echo "$names" | xargs -P "$jobs" -n 1 sh -c \
    'scratch/bin/36_exact "$0/instances/$1.in" "$0/exact/$1.out" > "$0/exact/$1.txt" && scratch/bin/local_scorer "$0/instances/$1.in" "$0/exact/$1.out" > "$0/exact/$1.score"' "$out"

small=$(echo "$names" | grep '_n10_' || true)
echo "$small" | xargs -P "$jobs" -n 1 sh -c \
    'scratch/bin/36_brute "$0/instances/$1.in" > "$0/brute/$1.txt" && awk "NR == 1 { \$3 = 1000000000000000 } 1" "$0/instances/$1.in" > "$0/brute/$1.in" && scratch/bin/36_brute "$0/brute/$1.in" > "$0/brute/$1.free.txt"' "$out"
uv run "$here/check.py" "$out" $small

uv run tools/evaluate.py scratch/bin/36_best "$set_dir" "$out/solver.tsv"
for name in $names; do scratch/bin/local_scorer "$set_dir/$name.in" "$out/solver/$name.out" > "$out/solver/$name.score"; done
uv run "$here/table.py" "$out"
