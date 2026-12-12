#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
BIN=47_soft MIN_N=0
build "$BIN" experiments/47_soft_walls/main.cpp
uv run tools/locked.py bash experiments/47_soft_walls/test.sh
subset() {
    local name=$1 set=$2 test=$3 dir=$OUT/sets/$1_$2
    mkdir -p "$dir"
    awk -F'\t' "NR == 1 || (split(\$3, v, \"-\") && ($test))" "instances/$set/manifest.tsv" > "$dir/manifest.tsv"
    awk -F'\t' 'NR > 1 { print $1 }' "$dir/manifest.tsv" | while read -r file; do ln -sf "$PWD/instances/$set/$file" "$dir/$file"; done
}
for set in plain judge_like dev holdout; do
    subset walls $set 'v[3] != "full" && !(v[2] == "none" && v[3] == "pinned")'
    subset prec $set 'v[3] == "full" && v[2] != "none"'
done
subset c500 plain '$4 == 500 && v[3] != "full" && !(v[2] == "none" && v[3] == "pinned")'
walls="$OUT/sets/walls_plain $OUT/sets/walls_judge_like"
prec="$OUT/sets/prec_plain $OUT/sets/prec_judge_like"

BASE="2.0 300 12 1 1 1000 4 50 1"
for SETS in "$walls" "$prec" instances/pins; do
    sweep base 0
    sweep base2 0
    mean_of bm base base2
done
SETS=$walls
for share in 50 75 90; do
    sweep "a_p0_s$share" 1 0 $share 0.3 30 0.2 0
    sweep "a_p1_s$share" 1 1 $share 1 30 0.2 0
done
SETS="$walls $prec"
sweep b_p0_s50 2 0 50 0.3 30 0.2 0
sweep b_p1_s50 2 1 50 1 30 0.2 0
SETS=instances/pins
sweep a_p1_s50_pins 1 1 50 1 30 0.2 1

BASE="4.3 300 12 1 1 1000 4 50 1" SETS="$walls $OUT/sets/walls_dev $OUT/sets/walls_holdout"
sweep best43 0
sweep best43b 0
sweep soft43 1 1 50 1 30 0.2 0
sweep soft43b 1 1 50 1 30 0.2 0
BASE="30 300 12 1 1 1000 4 50 1" SETS=$OUT/sets/c500_plain
sweep best30 0
uv run experiments/47_soft_walls/table.py "$OUT"
