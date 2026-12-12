#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
here=experiments/36_small_exact
out=scratch/36_small_exact
set_dir=$out/instances
jobs=3
KINDS="uniform-none-full-loose uniform-none-full-mid uniform-none-full-edge uniform-none-full-tight uniform-none-full-exact
       block-none-full-edge sparse-none-full-edge corr-none-full-edge safe-none-full-edge needle-none-full-edge
       sparse-none-full-mid safe-none-full-mid needle-none-full-mid
       uniform-pairs-full-edge uniform-many-full-edge uniform-chains-full-edge uniform-layers-full-edge uniform-local-full-edge
       uniform-none-wide-edge uniform-none-narrow-edge uniform-none-pinned-edge uniform-none-mixed-edge
       uniform-layers-pinned-edge uniform-local-pinned-tight sparse-layers-pinned-edge corr-pairs-wide-tight
       block-chains-pinned-mid uniform-many-mixed-tight safe-pairs-wide-edge"

build() { g++-14 -std=c++20 -O2 -Wall -Wextra -o "scratch/bin/$1" "$2" 2> >(grep -v 'overriding deployment version' >&2); }
build 36_exact "$here/exact.cpp"
build 36_brute tools/brute.cpp
build 36_best solver/main.cpp

rm -rf "$out/instances" "$out/exact" "$out/brute" "$out/solver" "$out/solver.tsv"
mkdir -p "$set_dir" "$out/exact" "$out/brute"
seed=36000
for kind in $KINDS; do
    for n in 10 15 20; do
        for copy in 1 2 3; do
            echo "plain $kind $n $seed"
            seed=$((seed + 1))
        done
    done
done | xargs -P "$jobs" -L 1 sh -c 'uv run tools/gen.py "$0" "$1" "$2" "$3" "'"$set_dir"'/$0_$1_n$2_s$3" || echo "cannot write $1 N=$2 seed $3" >&2' > "$set_dir/manifest.body"
{ printf 'file\tfamily\tvariant\tN\tM\tbudget\tseed\n'; sort "$set_dir/manifest.body"; } > "$set_dir/manifest.tsv"
rm "$set_dir/manifest.body"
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
