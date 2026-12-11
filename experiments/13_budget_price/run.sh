#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
set=scratch/instances/bind out=scratch/13_budget_price bin=scratch/bin/13_price
mkdir -p "$set" "$out"
if [ ! -f "$set/manifest.tsv" ]; then
    printf 'file\tfamily\tvariant\tN\tM\tbudget\tseed\n' > "$set/manifest.tsv"
    for n in 200 500; do
        for factor in 1.02 1.1 1.3; do
            for seed in 1 2; do
                name="bind_${factor}_n${n}_s${seed}.in"
                uv run experiments/13_budget_price/gen.py "$n" "$((n + seed))" "$factor" "$set/$name"
                printf '%s\t%s\tuniform-none-full-%s\t%s\t0\t%s\t%s\n' "$name" "$factor" "$factor" "$n" "$factor" "$((n + seed))" >> "$set/manifest.tsv"
            done
        done
    done
fi
g++-14 -std=c++20 -O2 -Wall -Wextra -o "$bin" experiments/13_budget_price/main.cpp 2> >(grep -v 'overriding deployment version' >&2)
pass() {
    local name="$1"
    shift
    echo "== $name"
    uv run tools/evaluate.py "$bin" "$set" "$out/$name.tsv" -- 2.0 300 12 1 1 "$@" | head -4
}
pass mu0 0 0
pass mu0.5 0.5 0
pass mu2 2 0
pass mu8 8 0
pass adapt 0 1
for name in mu0.5 mu2 mu8 adapt; do
    echo "== $name against mu0"
    uv run tools/compare.py "$out/mu0.tsv" "$out/$name.tsv"
done
