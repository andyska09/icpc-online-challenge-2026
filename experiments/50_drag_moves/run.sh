#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
MIN_N=0
SCREEN="$OUT/sets/prec_plain $OUT/sets/prec_judge_like"
FULL="$SCREEN $OUT/sets/prec_dev $OUT/sets/prec_holdout $OUT/sets/prec_mirror $OUT/sets/prec_mirror2"
counts() {
    local name=$1
    shift
    [ -f "$OUT/counts_$name.tsv" ] && return
    for dir in $SETS; do awk -F'\t' -v d="$dir" 'NR > 1 { print d "/" $1 }' "$dir/manifest.tsv"; done |
        uv run tools/locked.py xargs -P 8 -n 1 sh -c 'echo "$0 $(scratch/bin/50_drag '"$*"' < "$0" 2>&1 > /dev/null)"' > "$OUT/counts_$name.tsv"
}
base() {
    BIN=50_best BASE="$1" SETS=$2
    local name
    for name in "${@:3}"; do sweep "$name"; done
}
screen() {
    local name=$1 count=$2
    shift 2
    BIN=50_drag BASE="2.0 300 12 1 1 1000 4 50 1" SETS=$SCREEN
    sweep "$name" "$@"
    [ "$count" = 0 ] || counts "$name" $BASE $count
}
full() {
    local name=$1
    shift
    BIN=50_drag BASE="4.3 300 12 1 1 1000 4 50 1" SETS=$FULL
    sweep "$name" "$@"
}
chains() {
    BASE="4.3 300 12 1 1 1000 4 50 1" SETS=$OUT/sets/chains12
    local run
    for run in c1 c2 c3 c4; do
        BIN=50_best sweep "best43$run"
        BIN=50_drag sweep "drag43$run" 10 64 0 1
    done
}
if [ $# -gt 0 ]; then
    "$@"
    exit
fi
locked() { uv run tools/locked.py bash experiments/50_drag_moves/run.sh "$@"; }
need() {
    local dir
    for dir in $2; do [ -f "$OUT/${1}_${dir##*/}.tsv" ] || return 0; done
    [ "${3:-0}" != 0 ] && [ ! -f "$OUT/counts_$1.tsv" ]
}

git show 004c813:solver/main.cpp > "$OUT/best_004c813.cpp"
build 50_best "$OUT/best_004c813.cpp"
build 50_drag experiments/50_drag_moves/main.cpp
build 50_room experiments/50_drag_moves/room.cpp
locked bash experiments/50_drag_moves/test.sh
for set in plain judge_like dev holdout mirror mirror2; do
    dir=$OUT/sets/prec_$set
    mkdir -p "$dir"
    awk -F'\t' 'NR == 1 || $5 > 0' "instances/$set/manifest.tsv" > "$dir/manifest.tsv"
    awk -F'\t' 'NR > 1 { print $1 }' "$dir/manifest.tsv" | while read -r file; do ln -sf "$PWD/instances/$set/$file" "$dir/$file"; done
done
dir=$OUT/sets/chains12
mkdir -p "$dir"
awk -F'\t' 'NR == 1 || $3 == "uniform-chains-pin10-edge"' instances/mirror2/manifest.tsv > "$dir/manifest.tsv"
awk -F'\t' 'NR > 1 { print $1 }' "$dir/manifest.tsv" | while read -r file; do ln -sf "$PWD/instances/mirror2/$file" "$dir/$file"; done

{ need base "$SCREEN" || need base2 "$SCREEN"; } && locked base "2.0 300 12 1 1 1000 4 50 1" "$SCREEN" base base2
SETS=$SCREEN mean_of bm base base2
for share in 10 30 60; do
    for reach in 16 64; do
        need "s${share}_r$reach" "$SCREEN" 1 && locked screen "s${share}_r$reach" "$share $reach 1" "$share" "$reach"
        need "s${share}_r${reach}_b" "$SCREEN" && locked screen "s${share}_r${reach}_b" 0 "$share" "$reach" 0 1
    done
done
need s10_r64_b "$SCREEN" 1 && locked screen s10_r64_b "10 64 1 1" 10 64 0 1
SETS=$SCREEN against bm base2 s10_r16 s10_r64 s30_r16 s30_r64 s60_r16 s60_r64 s10_r16_b s10_r64_b s30_r16_b s30_r64_b s60_r16_b s60_r64_b
[ -f "$OUT/room.tsv" ] || for dir in $SCREEN; do
    awk -F'\t' -v d="$dir" -v o="$OUT/base_${dir##*/}" 'NR > 1 { f = $1; sub(/\.in$/, ".out", f); print d "/" $1, o "/" f }' "$dir/manifest.tsv"
done | uv run tools/locked.py xargs -P 8 -n 2 scratch/bin/50_room 16 > "$OUT/room.tsv"
echo "10 64 1" > "$OUT/best_variant.txt"
for run in "" b; do
    need "best43$run" "$FULL" && locked base "4.3 300 12 1 1 1000 4 50 1" "$FULL" "best43$run"
    need "drag43$run" "$FULL" && locked full "drag43$run" 10 64 0 1
done
need drag43c4 "$OUT/sets/chains12" && locked chains
uv run experiments/50_drag_moves/table.py "$OUT"
