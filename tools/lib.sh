set -euo pipefail
caller=$(cd "$(dirname "$0")" && pwd)
cd "$(dirname "${BASH_SOURCE[0]}")/.."
OUT=scratch/${caller##*/}
[[ $caller != */experiments/* ]] || mkdir -p "$OUT"
mkdir -p scratch/bin
SETS="instances/plain instances/dev"
MIN_N=150
PLAIN_KINDS="uniform-none-full-loose uniform-none-full-mid uniform-none-full-edge uniform-none-full-tight uniform-none-full-exact
             block-none-full-edge sparse-none-full-edge corr-none-full-edge safe-none-full-edge needle-none-full-edge
             sparse-none-full-mid safe-none-full-mid needle-none-full-mid
             uniform-pairs-full-edge uniform-many-full-edge uniform-chains-full-edge uniform-layers-full-edge uniform-local-full-edge
             uniform-none-wide-edge uniform-none-narrow-edge uniform-none-pinned-edge uniform-none-mixed-edge
             uniform-layers-pinned-edge uniform-local-pinned-tight sparse-layers-pinned-edge corr-pairs-wide-tight
             block-chains-pinned-mid uniform-many-mixed-tight safe-pairs-wide-edge"
TEST_FILES=(instances/dev/gain_sparse-layers-pinned-tight_n200_s1023.in instances/dev/gain_uniform-local-narrow-edge_n200_s1024.in
            instances/dev/cost_uniform-chains-full-tight_n200_s1065.in instances/dev/cost_uniform-local-pinned-exact_n100_s1059.in
            instances/dev/mixed_uniform-many-full-edge_n100_s1150.in instances/dev/mixed_corr-none-mixed-mid_n200_s1157.in
            instances/dev/cost_block-layers-mixed-mid_n100_s1057.in instances/dev/risk_block-chains-pinned-mid_n200_s1112.in
            instances/dev/risk_uniform-many-mixed-tight_n200_s1111.in instances/dev/mixed_corr-pairs-wide-tight_n100_s1152.in
            instances/dev/gain_block-none-mixed-exact_n100_s1016.in samples/01.in samples/02.in)

build() {
    local name=$1 source=$2
    shift 2
    g++-14 -std=c++20 -O2 -Wall -Wextra "$@" -o "scratch/bin/$name" "$source" 2> >(grep -v 'overriding deployment version' >&2)
}

build_san() {
    local name=$1 source=$2
    shift 2
    clang++ -std=c++20 -O1 -g -fsanitize=address,undefined "$@" -o "scratch/bin/$name" "$source" 2> >(grep -v 'overriding deployment version' >&2)
}

[ -x scratch/bin/local_scorer ] || build local_scorer local_scorer.cpp -std=c++17

sweep() {
    local name=$1 dir tsv
    shift
    for dir in $SETS; do
        tsv=$OUT/${name}_${dir##*/}.tsv
        [ -f "$tsv" ] && continue
        uv run tools/evaluate.py "scratch/bin/$BIN" "$dir" "$tsv" --min-n "$MIN_N" -- $BASE "$@" > "${tsv%.tsv}.log"
        echo "$name on ${dir##*/}: $(grep -E '^(zero-point|longest)' "${tsv%.tsv}.log" | tr '\n' ' ')"
    done
}

mean_of() {
    local name=$1 first=$2 second=$3 dir
    for dir in $SETS; do
        dir=${dir##*/}
        awk -F'\t' 'BEGIN { OFS = "\t" } NR == FNR { p[$1] = $5; next } FNR == 1 { print; next } { $5 = sprintf("%.10f", ($5 + p[$1]) / 2); print }' \
            "$OUT/${second}_$dir.tsv" "$OUT/${first}_$dir.tsv" > "$OUT/${name}_$dir.tsv"
    done
}

against() {
    local base=$1 dir name
    shift
    for dir in $SETS; do
        dir=${dir##*/}
        for name in "$@"; do
            echo "$name on $dir against $base: $(uv run tools/compare.py "$OUT/${base}_$dir.tsv" "$OUT/${name}_$dir.tsv" | grep '^all')"
        done
    done
}

test_cpp() {
    local source=$1 name=$2 log kind file args binary result runs=0 failed=0
    log=$( { build "$name" "$source" && build_san "${name}_san" "$source"; } 2>&1 ) && [ -z "$log" ] || { echo "$log"; echo FAIL; return 1; }
    while read -r kind file args; do
        binary=scratch/bin/$name
        [ "$kind" = san ] && binary+=_san
        runs=$((runs + 1))
        if result=$(UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 "$binary" $args < "$file" 2>&1) &&
           [[ $result =~ ^(ok|skip)\  && $result != *$'\n'* ]]; then
            continue
        fi
        failed=$((failed + 1))
        echo "$kind $file $args: $result"
    done
    echo "$name: $runs runs, $failed failed"
    [ "$failed" = 0 ] && echo PASS || { echo FAIL; return 1; }
}
