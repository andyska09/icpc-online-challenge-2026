#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
here=experiments/51_pin_share
runs=$OUT/runs
mkdir -p "$runs"

for pair in old:bbfdaf7 s10:520258b s30:fba2b20 s44:5740976; do
    git show "${pair#*:}:solver/main.cpp" > "$OUT/${pair%:*}.cpp"
    build "51_${pair%:*}" "$OUT/${pair%:*}.cpp"
done
build 51_best solver/main.cpp

grid() {
    local seed=51000 win prec budget shape family copy
    for win in pinned pin10 pin25 pin50; do
        for prec in none chains layers local; do
            for budget in mid edge tight; do
                for shape in block uniform; do
                    for family in plain cost; do
                        for copy in 1 2; do echo "$family $shape-$prec-$win-$budget 400 $seed"; seed=$((seed + 1)); done
                    done
                done
            done
        done
    done
}

confirm() {
    local seed=51400 family variant n copy
    while read -r family variant n; do
        for copy in 1 2 3 4; do echo "$family $variant $n $seed"; seed=$((seed + 1)); done
    done < "$OUT/confirm_cells.txt"
}

pass() {
    local name=$1 dir=$2 tsv=$runs/${1}_${2##*/}.tsv binary=${1%long}
    shift 2
    [ -f "$tsv" ] || uv run tools/evaluate.py "scratch/bin/51_${binary%b}" "$dir" "$tsv" -- "$@" > "${tsv%.tsv}.log"
    printf '%s on %s: ' "$name" "${dir##*/}"
    grep -E '^(zero-point|longest)' "${tsv%.tsv}.log" | tr '\n' ' '
    echo
}

[ -f "$OUT/grid/manifest.tsv" ] || grid | uv run tools/locked.py bash tools/write_set.sh "$OUT/grid"
for name in s44 old s10 s30 s44b; do pass "$name" "$OUT/grid"; done

[ -f "$OUT/confirm_cells.txt" ] || { uv run "$here/match.py" pick "$runs" > "$OUT/cells.tmp" && mv "$OUT/cells.tmp" "$OUT/confirm_cells.txt"; }
[ -f "$OUT/confirm/manifest.tsv" ] || confirm | uv run tools/locked.py bash tools/write_set.sh "$OUT/confirm"
for name in s44 old s10 s30 s44b best; do pass "$name" "$OUT/confirm"; done
pass bestlong "$OUT/confirm" 30

uv run "$here/match.py" table "$runs"

[ -f instances/mirror2/manifest.tsv ] || uv run tools/locked.py bash tools/make_instances.sh mirror2
for name in s44 old s10 s30 s44b; do pass "$name" instances/mirror2; done
uv run "$here/match.py" mirror "$runs"
