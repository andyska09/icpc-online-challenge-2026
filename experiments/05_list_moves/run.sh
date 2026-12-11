#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
dir="$root/experiments/05_list_moves"
bin="$root/scratch/bin"
dev="$root/scratch/instances/dev"
cd "$root"
mkdir -p "$dir/runs"

build() { g++-14 -std=c++20 -O2 -Wall -Wextra "$@" 2>&1 | grep -v "overriding deployment version" || true; }
build -o "$bin/05_lists.tmp" "$dir/main.cpp" && mv "$bin/05_lists.tmp" "$bin/05_lists"
build -o "$bin/04_main.tmp" "$root/experiments/04_plain_search/main.cpp" && mv "$bin/04_main.tmp" "$bin/04_main"
[ -x "$bin/local_scorer" ] || build -o "$bin/local_scorer" "$root/local_scorer.cpp"
for binary in 05_lists 04_main; do "$bin/$binary" 0.01 < "$root/samples/01.in" > /dev/null; done

variants=(
    "plain 04_main"
    "range 05_lists 0.3 0.001 8 0 1 0"
    "fixed 05_lists 0.3 0.001 8 50 1 0"
    "adapt 05_lists 0.3 0.001 8 50 1 1"
    "nocost 05_lists 0.3 0.001 8 50 0 1"
)
for line in "${variants[@]}"; do
    read -r name binary args <<< "$line"
    [ -s "$dir/runs/$name.tsv" ] && continue
    echo "== $name"
    uv run tools/evaluate.py "$bin/$binary" "$dev" "$dir/runs/$name.tsv" --jobs 5 -- 4.3 $args | tail -7
done
for name in range fixed adapt nocost; do
    echo "== $name against plain"
    uv run tools/compare.py "$dir/runs/plain.tsv" "$dir/runs/$name.tsv"
done
uv run "$dir/report.py" "$dir/runs"
