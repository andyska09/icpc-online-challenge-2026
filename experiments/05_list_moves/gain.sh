#!/usr/bin/env bash
set -euo pipefail
dir="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$dir/../.." && pwd)"
out="$dir/gain"
mkdir -p "$out"
one() {
    local b
    b=$(basename "$1" .in)
    "$2/scratch/bin/05_lists" 4.3 0.3 0.001 8 50 1 1 < "$1" > "$3/$b.out"
    echo "$b $("$2/scratch/bin/local_scorer" "$1" "$3/$b.out" | sed -n 's/^gain: //p')"
}
export -f one
ls "$root"/scratch/04_plain_search/gain/free_n{50,100,200,500}_s*.in | xargs -P 2 -n 1 bash -c 'one "$3" "$1" "$2"' _ "$root" "$out" \
    | sort > "$out/lists.txt"
grep -E "^miss" "$root/scratch/04_plain_search/run_output.txt" | awk '{print $2, $4, $6}' | sort > "$out/plain_lkh.txt"
join "$out/plain_lkh.txt" "$out/lists.txt" | awk '{ n = $1; sub(/_s.*/, "", n); p[n] += $2; l[n] += $3; a[n] += $4; c[n]++ }
    END { for (k in p) printf "%s\tplain %.1f\tlists %.1f\tLKH %.1f\tshare of the gap closed %.0f%%\n", k, p[k] / c[k], a[k] / c[k], l[k] / c[k], 100 * (a[k] - p[k]) / (l[k] - p[k]) }'
