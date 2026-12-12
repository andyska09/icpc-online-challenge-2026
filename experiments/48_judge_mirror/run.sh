#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
here=experiments/48_judge_mirror
runs=$OUT/runs
mkdir -p "$runs"

for pair in old:bbfdaf7 s10:520258b s30:fba2b20 s44:5740976; do
    git show "${pair#*:}:solver/main.cpp" > "$OUT/${pair%:*}.cpp"
    build "48_${pair%:*}" "$OUT/${pair%:*}.cpp"
    g++-14 -std=c++20 -O2 -o "scratch/bin/48_heap_${pair%:*}" "$OUT/${pair%:*}.cpp" "$here/heap.cpp" 2> /dev/null
done

for n in 100 150 200 250 300 350 400 450 500; do
    uv run tools/gen.py plain uniform-many-full-edge "$n" 10 "$OUT/memory_n$n" > /dev/null
    echo "N = $n: input $(wc -c < "$OUT/memory_n$n.in") bytes, peak heap in MB: $(for s in old s10 s30 s44; do
        "scratch/bin/48_heap_$s" 0.2 < "$OUT/memory_n$n.in" 2>&1 > /dev/null | awk '{ printf "%.2f ", $2 / 1048576 }'; done)"
done

kinds_and_families() {
    local seed=$1 kind_sizes=$2 family_sizes=$3 kind n cell
    for kind in $PLAIN_KINDS; do
        case $kind in uniform-none-full-loose|uniform-none-full-mid|uniform-none-full-edge|uniform-pairs-full-edge|uniform-none-pinned-edge|uniform-none-full-exact) continue ;; esac
        for n in $kind_sizes; do echo "plain $kind $n $seed"; seed=$((seed + 1)); done
    done
    for cell in $(cut -f2,3 instances/dev/manifest.tsv | tail -n +2 | sort -u | tr '\t' ':'); do
        for n in $family_sizes; do echo "${cell%%:*} ${cell#*:} $n $seed"; seed=$((seed + 1)); done
    done
}

constrained() {
    local seed=49000 shape prec win budget n
    for shape in uniform block sparse corr; do
        for prec in layers chains local; do
            for win in pinned mixed full; do
                for budget in loose mid edge; do
                    for n in 150 150; do echo "plain $shape-$prec-$win-$budget $n $seed"; seed=$((seed + 1)); done
                done
            done
        done
    done
    kinds_and_families "$seed" "350 350 450 450" "450 450"
}

CONFIRM="plain:sparse-local-pinned-loose:150 plain:sparse-layers-mixed-loose:150 plain:sparse-none-pinned-mid:150 plain:sparse-chains-pinned-loose:150
         plain:sparse-none-pinned-exact:150 plain:sparse-local-pinned-mid:150 plain:uniform-many-full-edge:450 cost:uniform-none-mixed-edge:450
         plain:uniform-chains-full-edge:400 plain:sparse-local-mixed-mid:150 plain:sparse-none-full-edge:450 plain:uniform-many-full-edge:400
         plain:uniform-chains-full-edge:300 plain:uniform-layers-pinned-edge:300 plain:uniform-chains-full-edge:350 plain:corr-layers-mixed-edge:150
         risk:block-chains-pinned-mid:100 plain:uniform-many-full-edge:150 gain:sparse-none-full-mid:150 plain:uniform-chains-full-edge:150
         plain:corr-chains-full-edge:150 gain:block-none-mixed-exact:150 plain:block-chains-pinned-mid:400 plain:sparse-none-pinned-edge:300
         plain:sparse-none-pinned-tight:300 plain:block-chains-pinned-mid:150 plain:uniform-none-wide-edge:150 cost:uniform-local-pinned-exact:450
         gain:uniform-many-mixed-tight:300 plain:safe-pairs-wide-edge:450 cost:block-pairs-wide-edge:400 cost:uniform-local-pinned-exact:400
         mixed:corr-pairs-wide-tight:450 plain:uniform-none-wide-edge:450 risk:sparse-none-full-loose:450 cost:uniform-local-pinned-exact:150
         plain:corr-pairs-wide-tight:150 plain:uniform-layers-pinned-edge:100 mixed:block-pairs-wide-edge:400 plain:block-chains-full-edge:150
         plain:uniform-many-mixed-tight:100 risk:block-pairs-wide-mid:150 plain:sparse-none-full-mid:450 risk:block-chains-pinned-mid:350
         plain:corr-local-full-edge:150 plain:uniform-local-full-edge:100 plain:block-chains-mixed-mid:150 gain:sparse-none-full-mid:300"

confirm() {
    local seed=50000 cell copy
    for cell in $CONFIRM; do
        for copy in 1 2 3 4; do echo "${cell//:/ } $seed"; seed=$((seed + 1)); done
    done
}

[ -f "$OUT/grid/manifest.tsv" ] || kinds_and_families 48500 "100 100 400 400" "150 150 300 300 400 400" | uv run tools/locked.py bash tools/write_set.sh "$OUT/grid"
[ -f "$OUT/grid2/manifest.tsv" ] || constrained | uv run tools/locked.py bash tools/write_set.sh "$OUT/grid2"
[ -f "$OUT/confirm/manifest.tsv" ] || confirm | uv run tools/locked.py bash tools/write_set.sh "$OUT/confirm"

pass() {
    local name=$1 dir=$2 tsv=$runs/${1}_${2##*/}.tsv
    shift 2
    [ -f "$tsv" ] || uv run tools/evaluate.py "scratch/bin/48_${name%b}" "$dir" "$tsv" --min-n 50 -- "$@" > "${tsv%.tsv}.log"
}

for dir in instances/plain instances/judge_like instances/dev instances/holdout instances/pins "$OUT/grid" "$OUT/grid2" "$OUT/confirm"; do
    for name in s44 old s10 s30 s44b; do pass "$name" "$dir"; done
done

[ -f instances/mirror/manifest.tsv ] || uv run tools/locked.py bash tools/make_instances.sh mirror
for name in s44 old s10 s30 s44b; do pass "$name" instances/mirror; done
[ -f "$runs/s44long_mirror.tsv" ] || uv run tools/evaluate.py scratch/bin/48_s44 instances/mirror "$runs/s44long_mirror.tsv" -- 30 > "$runs/s44long_mirror.log"

uv run "$here/match.py" "$runs" small
