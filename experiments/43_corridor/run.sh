#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
here=experiments/43_corridor
out=scratch/43_corridor
width=$out/width
src=scratch/instances/plain
old=scratch/42_width_sweep
mkdir -p "$out" scratch/bin
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/43_corridor "$here/main.cpp" 2> >(grep -v 'overriding deployment version' >&2)
bash "$here/test.sh" | tail -1
if [ ! -f "$width/manifest.tsv" ]; then
    rm -rf "$width"
    mkdir -p "$width"
    head -1 "$src/manifest.tsv" > "$out/width_manifest.tsv"
    awk -F'\t' '$3 == "uniform-none-narrow-edge" { print $1, $7 }' "$src/manifest.tsv" | while read -r file seed; do
        uv run tools/widen.py "$src/$file" "$seed" "$width" 5 10 20 40 80 160 >> "$out/width_manifest.tsv"
    done
    mv "$out/width_manifest.tsv" "$width/manifest.tsv"
fi
same=yes
for copy in "$width"/*.in; do cmp -s "$copy" "$old/set/$(basename "$copy")" || same=no; done
echo "the width set equals the copies of 42_width_sweep: $same"

dir_of() { if [ "$1" = width ]; then echo "$width"; else echo "scratch/instances/$1"; fi; }
min_of() { if [ "$1" = width ]; then echo 0; else echo 150; fi; }
run() {
    local name=$1 seconds=$2
    shift 2
    for set in width plain dev; do
        [ "$seconds" != 2.0 ] && [ "$set" != width ] && continue
        [ -f "$out/${name}_$set.tsv" ] && continue
        uv run tools/evaluate.py scratch/bin/43_corridor "$(dir_of "$set")" "$out/${name}_$set.tsv" --min-n "$(min_of "$set")" \
            -- "$seconds" 300 12 1 1 1000 4 "$@" > "$out/${name}_$set.log"
        echo "$name on $set: $(grep -E '^(zero-point|longest)' "$out/${name}_$set.log" | tr '\n' ' ')"
    done
}
mean_of() {
    awk -F'\t' 'BEGIN { OFS = "\t" } NR == FNR { if (FNR > 1) p[$1] = $5; next } FNR == 1 { print; next } { $5 = ($5 + p[$1]) / 2; print }' "$1" "$2" > "$3"
}
counters() {
    local name=$1 set=$2
    shift 2
    local dir=$out/counters/${name}_$set
    if [ ! -f "$dir/done" ]; then
        rm -rf "$dir"
        mkdir -p "$dir"
        awk -F'\t' -v m="$(min_of "$set")" 'NR > 1 && $4 >= m { print $1 }' "$(dir_of "$set")/manifest.tsv" > "$dir/list"
        uv run tools/locked.py xargs -P 8 -I{} sh -c "scratch/bin/43_corridor $* 1 < $(dir_of "$set")/{} > /dev/null 2> $dir/{}.err" < "$dir/list"
        touch "$dir/done"
    fi
    cat "$dir"/*.err | awk -v name="$name on $set" '
        /^step/ && $9 == 1 { steps++; none += $13 == 0; used += $15; left += $17 }
        /^step/ && $9 == 0 { mids++; mid_gains += $13 > 0; mid_used += $15 }
        /^pass/ { passes++; sec += $9; if ($9 > top) top = $9; aborted += $17; over += $13; if ($15 > 0) { gains++; gain += $15; changed += $11 } }
        END {
            printf "%s: %d end steps, %d of them without a gain, %.3f s used and %.3f s left on average;", name, steps, none, used / steps, left / steps
            if (mids) printf " %d steps before the end, %d with a gain, %.3f s each;", mids, mid_gains, mid_used / mids
            printf " %d passes, %.4f s each (longest %.4f), %d aborted, %d over the budget, %d with a gain of %.2e in ln Points and %.1f agents moved on average\n",
                passes, sec / passes, top, aborted, over, gains, gains ? gain / gains : 0, gains ? changed / gains : 0
        }'
}
against_base() {
    local base=$1 set=$2
    shift 2
    for name in "$@"; do
        echo "$name on $set against the mean of two base passes: $(uv run tools/compare.py "$out/${base}_$set.tsv" "$out/${name}_$set.tsv" | grep '^all')"
    done
}

run off 2.0 0 0 0
run off2 2.0 0 0 0
run d5 2.0 5 0 0.15
run d6 2.0 6 0 0.3
run d7 2.0 7 0 0.8
run d5_mid 2.0 5 1 0.15
run d7_short 2.0 7 0 0.25
for set in width plain dev; do
    mean_of "$out/off2_$set.tsv" "$out/off_$set.tsv" "$out/offmean_$set.tsv"
    echo "off2 on $set against off: $(uv run tools/compare.py "$out/off_$set.tsv" "$out/off2_$set.tsv" | grep '^all')"
done
for set in width plain dev; do against_base offmean "$set" d5 d6 d7 d5_mid d7_short; done
echo "== d5 by width"
uv run tools/compare.py "$out/offmean_width.tsv" "$out/d5_width.tsv" intervals
for set in plain dev; do
    for part in intervals precedence; do
        echo "== d5 on $set by $part"
        uv run tools/compare.py "$out/offmean_$set.tsv" "$out/d5_$set.tsv" "$part"
    done
done
counters d5 width 2.0 300 12 1 1 1000 4 5 0 0.15
counters d6 width 2.0 300 12 1 1 1000 4 6 0 0.3
counters d7 width 2.0 300 12 1 1 1000 4 7 0 0.8
for set in plain dev; do counters d5 "$set" 2.0 300 12 1 1 1000 4 5 0 0.15; done
counters d5_mid width 2.0 300 12 1 1 1000 4 5 1 0.15

run long_off 4.3 0 0 0
run long_off2 4.3 0 0 0
run long_d5 4.3 5 0 0.15
run long_d7 4.3 7 0 0.8
run long_d7_short 4.3 7 0 0.25
mean_of "$out/long_off2_width.tsv" "$out/long_off_width.tsv" "$out/long_offmean_width.tsv"
against_base long_offmean width long_d5 long_d7 long_d7_short
for name in long_d5 long_d7 long_d7_short; do
    echo "== $name on width by width"
    uv run tools/compare.py "$out/long_offmean_width.tsv" "$out/${name}_width.tsv" intervals
done
counters long_d7 width 4.3 300 12 1 1 1000 4 7 0 0.8
if [ $same = yes ]; then
    for name in long_off long_off2 long_d5 long_d7 long_d7_short; do
        echo "== $name: loss against the proven best in %, by width and N"
        awk -F'\t' 'NR == FNR { if ($7 == "yes") e[$1] = $4; next }
            FNR > 1 && ($1 in e) { split($1, p, "-"); split($1, q, "_"); v = 100 * (e[$1] - $5) / e[$1]
                s[p[3] " " q[3]] += v; c[p[3] " " q[3]]++; s[p[3] " all"] += v; c[p[3] " all"]++ }
            END { for (k in s) printf "%s\t%.3f\t%d\n", k, s[k] / c[k], c[k] }' "$old/exact.tsv" "$out/${name}_width.tsv" | sort
    done
fi
/usr/bin/time -l scratch/bin/43_corridor 2.0 300 12 1 1 1000 4 7 0 0.8 < "$width/plain_uniform-none-w160-edge_n500_s3118.in" 2>&1 > /dev/null |
    awk '/maximum resident/ { printf "peak memory at N = 500 with d = 7: %.1f MB\n", $1 / 1048576 }'
