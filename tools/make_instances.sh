#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

SIZES="10 10 10 20 20 20 20 50 50 50 50 50 100 100 100 100 100 100
       200 200 200 200 200 200 200 200 350 350 350 350 350 350 350 350 350
       500 500 500 500 500 500 500 500 500 500"

variants() {
    case $1 in
        gain) echo uniform-none-full-loose block-pairs-wide-mid sparse-none-full-mid \
                   uniform-many-mixed-tight block-chains-full-loose sparse-layers-pinned-tight \
                   uniform-local-narrow-edge block-none-mixed-exact corr-pairs-full-mid ;;
        cost) echo uniform-none-full-mid block-pairs-wide-edge uniform-chains-full-tight \
                   block-layers-mixed-mid sparse-many-full-edge uniform-local-pinned-exact \
                   block-none-full-tight corr-pairs-wide-mid uniform-none-mixed-edge ;;
        risk) echo uniform-none-full-loose block-pairs-wide-mid sparse-none-full-loose \
                   uniform-many-mixed-tight block-chains-pinned-mid sparse-layers-full-edge \
                   uniform-local-narrow-loose block-none-mixed-tight corr-pairs-full-exact ;;
        mixed) echo uniform-none-full-mid block-pairs-wide-edge sparse-none-full-mid \
                    corr-chains-full-edge corr-none-mixed-mid block-layers-pinned-mid \
                    uniform-many-full-edge sparse-local-wide-mid corr-pairs-wide-tight ;;
    esac
}

plan() {
    local seed=$1
    for family in gain cost risk mixed; do
        local list=($(variants $family)) i=0
        for n in $SIZES; do
            echo "$family ${list[$((i % ${#list[@]}))]} $n $seed"
            i=$((i + 1)) seed=$((seed + 1))
        done
    done
}

JUDGE_LIKE="uniform-none-full-tight uniform-none-wide-edge uniform-none-mixed-edge uniform-chains-full-edge
            uniform-layers-full-edge uniform-layers-pinned-edge uniform-local-pinned-tight uniform-many-full-edge
            uniform-many-mixed-tight block-chains-pinned-mid corr-none-full-edge corr-pairs-wide-tight
            needle-none-full-edge safe-none-full-edge safe-pairs-wide-edge sparse-none-full-edge sparse-none-full-mid"

plan_judge_like() {
    local seed=$1
    for kind in $JUDGE_LIKE; do
        for n in 150 150 150 300 300 300 500 500 500; do
            echo "plain $kind $n $seed"
            seed=$((seed + 1))
        done
    done
}

write_set() {
    local dir=scratch/instances/$1
    rm -rf "$dir"
    mkdir -p "$dir"
    "${3:-plan}" "$2" | xargs -P 2 -L 1 sh -c \
        'uv run tools/gen.py "$0" "$1" "$2" "$3" "'"$dir"'/$0_$1_n$2_s$3"' > "$dir/manifest.body"
    { printf 'file\tfamily\tvariant\tN\tM\tbudget\tseed\n'; sort "$dir/manifest.body"; } > "$dir/manifest.tsv"
    rm "$dir/manifest.body"
}

write_small() {
    local dir=scratch/instances/small
    rm -rf "$dir"
    uv run tools/gen_small.py "$dir"
    for f in "$dir"/*.in; do scratch/bin/brute "$f" > "${f%.in}.brute"; done
}

build() {
    g++-14 -std=c++20 -O2 -Wall -Wextra -o "scratch/bin/$1" "tools/$1.cpp" 2>&1 \
        | { grep -v 'overriding deployment version' || true; }
}

mkdir -p scratch/bin
build random_valid
build brute
case "${1:-all}" in
    dev) write_set dev 1000 ;;
    holdout) write_set holdout 2000 ;;
    judge_like) write_set judge_like 4000 plan_judge_like ;;
    small) write_small ;;
    all) write_set dev 1000; write_set holdout 2000; write_small ;;
esac
