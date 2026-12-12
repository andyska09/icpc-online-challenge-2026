#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/44_combined/test
mkdir -p "$out"
for name in 40_reach_lists 41_relax_pins 44_combined; do
    g++-14 -std=c++20 -O2 -Wall -Wextra -include tools/fake_clock.hpp -o "$out/fake_${name%%_*}" "experiments/$name/main.cpp" 2> >(grep -v 'overriding deployment version' >&2)
done
plain=scratch/instances/plain
dev=scratch/instances/dev
files=($(ls $plain/plain_uniform-none-pinned-edge_*.in $plain/plain_uniform-chains-full-edge_*.in $plain/plain_uniform-local-full-edge_*.in)
       $(ls $plain/plain_uniform-none-mixed-edge_*.in $plain/plain_uniform-local-pinned-tight_*.in $plain/plain_uniform-none-full-edge_*.in | awk 'NR % 2 == 1')
       $dev/gain_sparse-layers-pinned-tight_n200_s1023.in $dev/cost_uniform-chains-full-tight_n200_s1065.in
       $dev/mixed_uniform-many-full-edge_n100_s1150.in $dev/mixed_corr-none-mixed-mid_n200_s1157.in
       $dev/cost_block-none-full-tight_n500_s1087.in samples/01.in samples/02.in)
uv run experiments/44_combined/gates.py $plain $dev samples > "$out/gates.tsv"
args=(0.004 300 12 1 1 1000 4)
status=PASS
stages=0 lists=0
fail() { status=FAIL; echo "$1"; }
for f in "${files[@]}"; do
    name=$(basename "$f")
    gate=$(awk -F'\t' -v f="$name" '$1 == f { print $2; exit }' "$out/gates.tsv")
    old=$("$out/fake_40" "${args[@]}" 0 20 8 < "$f")
    old_stages=$("$out/fake_41" "${args[@]}" 50 0.03 0 1 < "$f")
    old_lists=$("$out/fake_40" "${args[@]}" 1 20 8 < "$f")
    off=$("$out/fake_44" "${args[@]}" 0 0 < "$f")
    only_stages=$("$out/fake_44" "${args[@]}" 50 0 < "$f")
    only_lists=$("$out/fake_44" "${args[@]}" 0 1 < "$f")
    both=$("$out/fake_44" "${args[@]}" < "$f")
    [ "$off" = "$old" ] || fail "both parts off differ from the solver of experiment 40 with its lists off: $name"
    [ "$only_stages" = "$old_stages" ] || fail "the stages differ from the solver of experiment 41: $name"
    if [ "$gate" = lists ]; then want=$old_lists; else want=$old; fi
    [ "$only_lists" = "$want" ] || fail "the lists differ from the solver of experiment 40 on an instance of the gate $gate: $name"
    case $gate in
        stages) want=$old_stages; [ "$both" = "$old" ] || stages=$((stages + 1)) ;;
        lists) want=$old_lists; [ "$both" = "$old" ] || lists=$((lists + 1)) ;;
        *) want=$old ;;
    esac
    [ "$both" = "$want" ] || fail "both parts on differ from the part of the gate $gate: $name"
done
echo "fixed work on ${#files[@]} instances: the stages change the order on $stages, the lists on $lists"
echo $status
[ $status = PASS ]
