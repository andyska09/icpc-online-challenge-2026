#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
here=experiments/52_soft_budget
uv run tools/locked.py bash $here/test.sh
BIN=52_soft MIN_N=0
build $BIN $here/main.cpp
bash $here/count.sh "$OUT/count.cpp"
build 52_count "$OUT/count.cpp"
SETS="instances/plain instances/judge_like instances/mirror instances/dev instances/holdout"
counts() {
    local name=$1 dir file
    shift
    for dir in $SETS; do
        file=$OUT/count_${name}_${dir##*/}.tsv
        [ -f "$file" ] && continue
        awk -F'\t' 'NR > 1 { print $1 }' "$dir/manifest.tsv" |
            uv run tools/locked.py xargs -P 8 -n 1 sh -c 'echo "$0 $(scratch/bin/52_count '"$*"' < '"$dir"'/"$0" 2>&1 > /dev/null)"' > "$file.part"
        mv "$file.part" "$file"
    done
}
BASE=2.0
sweep off 0
sweep off2 0
for share in 25 50 75; do
    for limit in 1.02 1.2; do
        sweep "s${share}_l$limit" 1 $share $limit
        counts "s${share}_l$limit" 2.0 1 $share $limit
    done
done
[ -f "$OUT/winner.txt" ] || uv run $here/table.py "$OUT" winner > "$OUT/winner.txt"
read -r share limit < "$OUT/winner.txt"
BASE=4.3 SETS="$SETS instances/mirror2"
sweep off43 0
sweep off43b 0
sweep on43 1 $share $limit
sweep on43b 1 $share $limit
counts off43 4.3 0
counts on43 4.3 1 $share $limit
uv run $here/table.py "$OUT" table
