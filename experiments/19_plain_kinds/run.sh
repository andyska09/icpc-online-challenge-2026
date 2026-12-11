#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
here=experiments/19_plain_kinds
set_dir=scratch/instances/plain
out=scratch/19_plain_kinds
KINDS="uniform-none-full-loose uniform-none-full-mid uniform-none-full-edge uniform-none-full-tight uniform-none-full-exact
       block-none-full-edge sparse-none-full-edge corr-none-full-edge safe-none-full-edge needle-none-full-edge
       sparse-none-full-mid safe-none-full-mid needle-none-full-mid
       uniform-pairs-full-edge uniform-many-full-edge uniform-chains-full-edge uniform-layers-full-edge uniform-local-full-edge
       uniform-none-wide-edge uniform-none-narrow-edge uniform-none-pinned-edge uniform-none-mixed-edge
       uniform-layers-pinned-edge uniform-local-pinned-tight sparse-layers-pinned-edge corr-pairs-wide-tight
       block-chains-pinned-mid uniform-many-mixed-tight safe-pairs-wide-edge"
mkdir -p "$out" scratch/bin
rm -rf "$set_dir"
mkdir -p "$set_dir"
seed=3000
for kind in $KINDS; do
    for n in 150 300 500; do
        for copy in 1 2; do
            echo "plain $kind $n $seed"
            seed=$((seed + 1))
        done
    done
done | xargs -P 4 -L 1 sh -c 'uv run tools/gen.py "$0" "$1" "$2" "$3" "'"$set_dir"'/$0_$1_n$2_s$3"' > "$set_dir/manifest.body"
{ printf 'file\tfamily\tvariant\tN\tM\tbudget\tseed\n'; sort "$set_dir/manifest.body"; } > "$set_dir/manifest.tsv"
rm "$set_dir/manifest.body"
git show 7df2c9c:solver/main.cpp > "$out/old.cpp"
build() { g++-14 -std=c++20 -O2 -o "scratch/bin/$1" "$2" 2> >(grep -v 'overriding deployment version' >&2); }
build 19_old "$out/old.cpp"
build 19_best solver/main.cpp
uv run tools/evaluate.py scratch/bin/19_old "$set_dir" "$out/old.tsv"
uv run tools/evaluate.py scratch/bin/19_best "$set_dir" "$out/best.tsv"
uv run tools/evaluate.py scratch/bin/19_best "$set_dir" "$out/long.tsv" -- 30
uv run "$here/kinds.py" "$set_dir/manifest.tsv" "$out/old.tsv" "$out/best.tsv" "$out/long.tsv"
