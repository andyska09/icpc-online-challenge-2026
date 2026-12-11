#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/09_exact experiments/09_narrow_exact/exact.cpp 2> >(grep -v 'overriding deployment version' >&2)
bash experiments/09_narrow_exact/small.sh | tail -1
mkdir -p scratch/09_narrow_exact/out
printf 'instance\tN\twidest open set\tbest solver\texact order\tupper bound\tloss\n'
for f in scratch/instances/dev/*narrow*.in; do
    name=$(basename "$f" .in)
    read -r n widest points bound _ _ < <(scratch/bin/09_exact "$f" "scratch/09_narrow_exact/out/$name.out" 2>/dev/null)
    scored=$(scratch/bin/local_scorer "$f" "scratch/09_narrow_exact/out/$name.out" | sed -n 's/^points: //p')
    ours=$(awk -F'\t' -v f="$name.in" '$1 == f { print $5 }' scratch/runs/confirm/best.tsv)
    printf '%s\t%s\t%s\t%.4f\t%.4f\t%.4f\t%.4f\n' "$name" "$n" "$widest" "$ours" "$scored" "$bound" "$(echo "$scored - $ours" | bc -l)"
done
