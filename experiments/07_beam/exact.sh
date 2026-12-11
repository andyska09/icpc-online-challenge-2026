#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
g++-14 -std=c++20 -O2 -Wall -Wextra -o "$root/scratch/bin/07_test" "$root/experiments/07_beam/test.cpp" 2>&1 | grep -v "overriding deployment" || true
out="$root/scratch/07_beam/exact"
mkdir -p "$out"
ls "$root"/scratch/instances/small/*.in | xargs -P 8 -I{} sh -c '"$1/scratch/bin/07_test" exact < "$2" > "$3/$(basename "$2" .in).txt" || true' _ "$root" {} "$out"
fails=$(grep -l FAIL "$out"/*.txt || true)
for f in $fails; do echo "== $(basename "$f")"; cat "$f"; done
echo "instances: $(ls "$out"/*.txt | wc -l), failing: $(echo -n "$fails" | grep -c . || true)"
