#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
here=experiments/43_corridor
width=$OUT/width
src=instances/plain
old=scratch/42_width_sweep
BIN=43_corridor
build "$BIN" "$here/main.cpp"
bash "$here/test.sh" | tail -1
if [ ! -f "$width/manifest.tsv" ]; then
    rm -rf "$width"
    mkdir -p "$width"
    head -1 "$src/manifest.tsv" > "$OUT/width_manifest.tsv"
    awk -F'\t' '$3 == "uniform-none-narrow-edge" { print $1, $7 }' "$src/manifest.tsv" | while read -r file seed; do
        uv run tools/widen.py "$src/$file" "$seed" "$width" 5 10 20 40 80 160 >> "$OUT/width_manifest.tsv"
    done
    mv "$OUT/width_manifest.tsv" "$width/manifest.tsv"
fi
same=yes
for copy in "$width"/*.in; do cmp -s "$copy" "$old/set/$(basename "$copy")" || same=no; done
echo "the width set equals the copies of 42_width_sweep: $same"

counters() {
    local name=$1 set=$2
    shift 2
    local dir=$OUT/counters/${name}_${set##*/}
    if [ ! -f "$dir/done" ]; then
        rm -rf "$dir"
        mkdir -p "$dir"
        awk -F'\t' -v m="$MIN_N" 'NR > 1 && $4 >= m { print $1 }' "$set/manifest.tsv" > "$dir/list"
        uv run tools/locked.py xargs -P 8 -I{} sh -c "scratch/bin/$BIN $BASE $* 1 < $set/{} > /dev/null 2> $dir/{}.err" < "$dir/list"
        touch "$dir/done"
    fi
    cat "$dir"/*.err | awk -v name="$name on ${set##*/}" '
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

SETS="$width instances/plain instances/dev" BASE="2.0 300 12 1 1 1000 4"
sweep off 0 0 0
sweep off2 0 0 0
sweep d5 5 0 0.15
sweep d6 6 0 0.3
sweep d7 7 0 0.8
sweep d5_mid 5 1 0.15
sweep d7_short 7 0 0.25
mean_of offmean off off2
against off off2
against offmean d5 d6 d7 d5_mid d7_short
echo "== d5 by width"
uv run tools/compare.py "$OUT/offmean_width.tsv" "$OUT/d5_width.tsv" intervals
for set in plain dev; do
    for part in intervals precedence; do
        echo "== d5 on $set by $part"
        uv run tools/compare.py "$OUT/offmean_$set.tsv" "$OUT/d5_$set.tsv" "$part"
    done
done
counters d5 "$width" 5 0 0.15
counters d6 "$width" 6 0 0.3
counters d7 "$width" 7 0 0.8
for set in instances/plain instances/dev; do counters d5 "$set" 5 0 0.15; done
counters d5_mid "$width" 5 1 0.15

SETS=$width BASE="4.3 300 12 1 1 1000 4"
sweep long_off 0 0 0
sweep long_off2 0 0 0
sweep long_d5 5 0 0.15
sweep long_d7 7 0 0.8
sweep long_d7_short 7 0 0.25
mean_of long_offmean long_off long_off2
against long_offmean long_d5 long_d7 long_d7_short
for name in long_d5 long_d7 long_d7_short; do
    echo "== $name on width by width"
    uv run tools/compare.py "$OUT/long_offmean_width.tsv" "$OUT/${name}_width.tsv" intervals
done
counters long_d7 "$width" 7 0 0.8
if [ $same = yes ]; then
    for name in long_off long_off2 long_d5 long_d7 long_d7_short; do
        echo "== $name: loss against the proven best in %, by width and N"
        awk -F'\t' 'NR == FNR { if ($7 == "yes") e[$1] = $4; next }
            FNR > 1 && ($1 in e) { split($1, p, "-"); split($1, q, "_"); v = 100 * (e[$1] - $5) / e[$1]
                s[p[3] " " q[3]] += v; c[p[3] " " q[3]]++; s[p[3] " all"] += v; c[p[3] " all"]++ }
            END { for (k in s) printf "%s\t%.3f\t%d\n", k, s[k] / c[k], c[k] }' "$old/exact.tsv" "$OUT/${name}_width.tsv" | sort
    done
fi
/usr/bin/time -l scratch/bin/43_corridor 2.0 300 12 1 1 1000 4 7 0 0.8 < "$width/plain_uniform-none-w160-edge_n500_s3118.in" 2>&1 > /dev/null |
    awk '/maximum resident/ { printf "peak memory at N = 500 with d = 7: %.1f MB\n", $1 / 1048576 }'
