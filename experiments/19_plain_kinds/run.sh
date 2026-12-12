#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
here=experiments/19_plain_kinds
set_dir=instances/plain
out=scratch/19_plain_kinds
mkdir -p "$out" scratch/bin
bash tools/make_instances.sh plain
git show 7df2c9c:solver/main.cpp > "$out/old.cpp"
build() { g++-14 -std=c++20 -O2 -o "scratch/bin/$1" "$2" 2> >(grep -v 'overriding deployment version' >&2); }
build 19_old "$out/old.cpp"
build 19_best solver/main.cpp
uv run tools/evaluate.py scratch/bin/19_old "$set_dir" "$out/old.tsv"
uv run tools/evaluate.py scratch/bin/19_best "$set_dir" "$out/best.tsv"
uv run tools/evaluate.py scratch/bin/19_best "$set_dir" "$out/long.tsv" -- 30
uv run "$here/kinds.py" "$set_dir/manifest.tsv" "$out/old.tsv" "$out/best.tsv" "$out/long.tsv"
