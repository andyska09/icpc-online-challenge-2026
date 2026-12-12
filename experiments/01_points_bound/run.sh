#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
here="$root/experiments/01_points_bound"
dir="$root/scratch/01_points_bound"
bin="$root/scratch/bin"
mkdir -p "$bin" "$dir"
for name in bound brute; do
    g++-14 -std=c++20 -O2 -Wall -Wextra -o "$bin/$name" "$root/tools/$name.cpp"
done
g++-14 -std=c++20 -O2 -o "$dir/local_scorer" "$root/local_scorer.cpp"

rm -rf "$dir/instances" "$dir/out" "$dir/orders"
mkdir -p "$dir/out"
uv run "$here/gen.py" "$dir/instances"
export bin dir
find "$dir/instances" -name '*.in' -exec basename {} .in \; | xargs -P 2 -I{} bash -c \
    '"$bin/brute" "$dir/instances/$1.in" > "$dir/out/$1.brute" &&
     "$bin/bound" "$dir/instances/$1.in" > "$dir/out/$1.bound"' _ {}
uv run "$here/check.py" "$dir" "$dir/local_scorer"
