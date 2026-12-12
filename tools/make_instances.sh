#!/usr/bin/env bash
source "$(dirname "$0")/lib.sh"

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

plan_plain() {
    local seed=$1 kind n copy
    for kind in $PLAIN_KINDS; do
        for n in 150 300 500; do
            for copy in 1 2; do
                echo "plain $kind $n $seed"
                seed=$((seed + 1))
            done
        done
    done
}

plan_pins() {
    local seed=$1 shape budget n
    for shape in uniform block sparse corr safe needle; do
        for budget in loose mid edge tight exact; do
            for n in 150 300 500; do
                echo "plain $shape-none-pinned-$budget $n $seed"
                seed=$((seed + 1))
            done
        done
    done
}

MIRROR="plain:sparse-none-pinned-mid:150 plain:sparse-layers-mixed-loose:150 plain:uniform-chains-full-edge:400 cost:uniform-local-pinned-exact:150 plain:sparse-none-full-edge:450
        plain:uniform-chains-full-edge:300 gain:block-none-mixed-exact:150 plain:sparse-none-pinned-exact:150 plain:uniform-many-mixed-tight:150 plain:block-chains-pinned-mid:400
        plain:block-chains-pinned-mid:150 gain:uniform-many-mixed-tight:300 cost:uniform-local-pinned-exact:400 plain:sparse-layers-mixed-loose:150 plain:block-chains-pinned-mid:400
        plain:sparse-none-pinned-exact:150 plain:block-chains-pinned-mid:400 mixed:block-pairs-wide-edge:400 plain:sparse-layers-mixed-loose:150 gain:block-none-mixed-exact:150
        plain:sparse-layers-mixed-loose:150 cost:uniform-local-pinned-exact:450 plain:block-chains-pinned-mid:400 plain:corr-local-full-edge:150 gain:sparse-none-full-mid:300"

plan_mirror() {
    local seed=$1 cell copy
    for cell in $MIRROR; do
        for copy in 1 2 3 4; do
            echo "${cell//:/ } $seed"
            seed=$((seed + 1))
        done
    done
}

MIRROR2_CHANGES="10:plain:uniform-chains-pin10-edge:400 17:plain:uniform-chains-pin10-edge:400 23:plain:uniform-chains-pin10-edge:400"

plan_mirror2() {
    local cells=($MIRROR) change
    for change in $MIRROR2_CHANGES; do cells[${change%%:*}-1]=${change#*:}; done
    MIRROR="${cells[*]}" plan_mirror "$1"
}

write_set() {
    local name=$1
    shift
    "$@" | bash tools/write_set.sh "instances/$name"
}

write_small() {
    local dir=instances/small
    build brute tools/brute.cpp
    rm -rf "$dir"
    uv run tools/gen_small.py "$dir"
    for f in "$dir"/*.in; do scratch/bin/brute "$f" > "${f%.in}.brute"; done
}

case "${1:-all}" in
    dev) write_set dev plan 1000 ;;
    holdout) write_set holdout plan 2000 ;;
    judge_like) write_set judge_like plan_judge_like 4000 ;;
    plain) write_set plain plan_plain 3000 ;;
    pins) write_set pins plan_pins 7000 ;;
    mirror) write_set mirror plan_mirror 48000 ;;
    mirror2) write_set mirror2 plan_mirror2 51500 ;;
    small) write_small ;;
    all) write_set dev plan 1000; write_set holdout plan 2000; write_small ;;
esac
