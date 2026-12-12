#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
dir="$root/experiments/04_plain_search"
bin="$root/scratch/bin"
dev="$root/instances/dev"
small="$root/scratch/01_points_bound"
log="$dir/logs"
mkdir -p "$bin" "$log"
cd "$root"

build() { g++-14 -std=c++20 -O2 -Wall -Wextra "$@" 2>&1 | grep -v "overriding deployment version" || true; }
build -o "$bin/04_main.tmp" "$dir/main.cpp" && mv "$bin/04_main.tmp" "$bin/04_main"
build -Wno-return-type -o "$bin/04_check" "$dir/check.cpp"
[ -x "$bin/local_scorer" ] || build -o "$bin/local_scorer" "$root/local_scorer.cpp"
[ -x "$bin/bound" ] || build -o "$bin/bound" "$root/tools/bound.cpp"
[ -f "$small/out/0000_free.brute" ] || bash "$root/experiments/01_points_bound/run.sh"

echo "(a) fast updates and validity tests against a full recomputation"
uv run tools/locked.py "$bin/04_check" moves 300 7 "$root"/samples/*.in "$small"/instances/*.in | tee "$log/a_moves_small.txt" || true
uv run tools/locked.py "$bin/04_check" moves 5000 11 "$dev"/*.in | tee "$log/a_moves_dev.txt" || true

echo "(b) small instances against the exhaustive search"
uv run tools/locked.py uv run "$dir/small.py" "$bin/04_main" "$bin/local_scorer" "$small/instances" "$small/out" "$dir/small_0.2" 0.2 | tee "$log/b_small.txt" || true

echo "(c) gain-only instances against LKH-3 and CP-SAT"
rm -rf "$dir/gain"
uv run "$dir/gain_gen.py" "$dir/gain"
uv run tools/locked.py uv run --with elkai --with ortools python "$dir/gain_check.py" "$bin/04_main" "$bin/local_scorer" "$dir/gain" | tee "$log/c_gain.txt" || true

echo "(d) dev set at four time limits"
mkdir -p "$dir/runs" "$dir/bounds"
for t in 0.5 1 2 4; do
    uv run tools/evaluate.py "$bin/04_main" "$dev" "$dir/runs/dev_$t.tsv" --jobs 5 -- "$t" | tail -7
done
export bin dir
find "$dev" -name '*.in' -exec basename {} .in \; | uv run tools/locked.py xargs -P 2 -I{} bash -c \
    '[ -s "$dir/bounds/$1.bound" ] || "$bin/bound" "$2/$1.in" > "$dir/bounds/$1.bound"' _ {} "$dev"

echo "(a) points of full runs against the organizers' scorer"
for t in 0.5 1 2 4; do
    for f in "$dev"/*.in; do echo "$f $dir/runs/dev_$t/$(basename "$f" .in).out"; done
done > "$log/points_list.txt"
for f in "$small"/instances/*.in; do echo "$f $dir/small_0.2/$(basename "$f" .in).out"; done >> "$log/points_list.txt"
uv run tools/locked.py "$bin/04_check" points "$bin/local_scorer" "$log/points_list.txt" | tee "$log/a_points.txt" || true

echo "moves per second: one process, with the lock of tools/evaluate.py"
uv run tools/locked.py "$bin/04_check" speed 0.5 "$dev"/*.in > "$log/speed.tsv"

uv run "$dir/report.py" "$dir/runs" "$dir/bounds" "$log/speed.tsv" | tee "$log/d_table.txt" || true

echo
echo "summary"
for check in a_moves_small a_moves_dev a_points b_small c_gain d_table; do
    echo "$check: $(tail -1 "$log/$check.txt")"
done
