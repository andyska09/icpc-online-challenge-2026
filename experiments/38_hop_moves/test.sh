#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
src=experiments/38_hop_moves
out_dir=scratch/38_hop_moves
mkdir -p "$out_dir"
if ! out=$(g++-14 -std=c++20 -O2 -Wall -Wextra -o "$out_dir/test" "$src/test.cpp" 2>&1 &&
           clang++ -std=c++20 -O1 -g -fsanitize=address,undefined -o "$out_dir/test_san" "$src/test.cpp" 2>&1); then
    echo "$out"
    echo FAIL
    exit 1
fi
out=$(echo "$out" | grep -v "overriding deployment version" || true)
if [ -n "$out" ]; then
    echo "$out"
    echo FAIL
    exit 1
fi
export UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1
dev=scratch/instances/dev
files=($dev/gain_sparse-layers-pinned-tight_n200_s1023.in $dev/cost_uniform-local-pinned-exact_n100_s1059.in
       $dev/mixed_block-layers-pinned-mid_n500_s1176.in $dev/risk_block-chains-pinned-mid_n200_s1112.in
       $dev/cost_block-layers-mixed-mid_n100_s1057.in $dev/gain_uniform-many-mixed-tight_n200_s1021.in
       $dev/gain_block-none-mixed-exact_n100_s1016.in $dev/mixed_corr-none-mixed-mid_n350_s1166.in
       $dev/cost_block-pairs-wide-edge_n200_s1064.in $dev/mixed_sparse-local-wide-mid_n200_s1160.in
       $dev/risk_uniform-local-narrow-loose_n100_s1105.in $dev/cost_uniform-chains-full-tight_n200_s1065.in
       samples/01.in samples/02.in)
status=PASS
for f in "${files[@]}"; do
    for run in "test 20000" "test_san 2000"; do
        read -r bin steps <<< "$run"
        if res=$("$out_dir/$bin" "$steps" < "$f" 2>&1) && [[ $res =~ ^(ok|skip)\  && $res != *$'\n'* ]]; then :; else status=FAIL; fi
        echo "$bin $(basename "$f"): $res"
    done
done
echo $status
[ $status = PASS ]
