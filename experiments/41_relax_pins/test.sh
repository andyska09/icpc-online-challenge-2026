#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/41_relax_pins/test
if [ "${1:-}" = one ]; then
    bin=$2 width=$3 file=$4
    base=$out/$(basename "$bin").$width.$(basename "$file" .in)
    "scratch/bin/$bin" 0.5 300 12 1 1 1000 4 50 0.03 "$width" 0 1 <"$file" >"$base.out" 2>"$base.err"
    valid=$(scratch/bin/local_scorer "$file" "$base.out" | sed -n 's/^valid: //p')
    extra=$(grep -cv '^freed ' "$base.err" || true)
    used=$(grep -c '^freed ' "$base.err" || true)
    fallback=$(grep -c 'fallback 1' "$base.err" || true)
    echo "$bin $width $file ${valid:-none} $used $fallback $extra"
    exit 0
fi
mkdir -p "$out" scratch/bin
rm -f "$out"/*
quiet() { grep -v 'overriding deployment version' >&2 || true; }
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/41_relax experiments/41_relax_pins/main.cpp 2> >(quiet)
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/41_state experiments/41_relax_pins/test.cpp 2> >(quiet)
clang++ -std=c++20 -O1 -g -fsanitize=address,undefined -o scratch/bin/41_relax_san experiments/41_relax_pins/main.cpp
for set in dev plain; do
    awk -F'\t' -v d="scratch/instances/$set" 'NR > 1 && $3 ~ /-(pinned|mixed|narrow|wide)-/ { print d "/" $1 }' "scratch/instances/$set/manifest.tsv"
done >"$out/files.txt"
awk 'NR % 6 == 1' "$out/files.txt" >"$out/sample.txt"
for width in 0 8 1000000; do
    sed "s/^/41_relax $width /" "$out/files.txt"
    sed "s/^/41_relax_san $width /" "$out/sample.txt"
done | uv run tools/locked.py xargs -P 8 -n 3 bash experiments/41_relax_pins/test.sh one >"$out/runs.txt"
for width in 0 8 1000000; do
    xargs -n 1 echo "0.2 50 $width" <"$out/files.txt"
done | uv run tools/locked.py xargs -P 8 -n 4 scratch/bin/41_state >"$out/state.txt"
awk '{ k = $1 " width " $2; runs[k]++; bad[k] += ($4 != "yes"); used[k] += $5; back[k] += $6; noise[k] += $7 }
     END { for (k in runs) printf "%s: %d runs, invalid %d, two stages %d, fallback %d, other stderr lines %d\n", k, runs[k], bad[k], used[k], back[k], noise[k] }' "$out/runs.txt" | sort
awk '$2 == "freed" { runs++; relaxed += $5; differs += !$7; bad += !$9 } $2 != "freed" { other++ }
     END { printf "state check: %d runs, %d relaxed, lo hi succ pred arc_ok differ after the two stages in %d, invalid %d, start over the budget %d\n", runs, relaxed, differs, bad, other }' "$out/state.txt"
awk 'FNR == NR && ($4 != "yes" || ($1 == "41_relax_san" && $7 > 0)) { bad++ } FNR != NR && $2 == "freed" && (!$7 || !$9) { bad++ }
     END { if (bad) { print "FAIL"; exit 1 } print "PASS" }' "$out/runs.txt" "$out/state.txt"
