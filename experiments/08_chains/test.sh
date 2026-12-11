#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
dir=experiments/08_chains
if ! out=$(g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/08_test $dir/test.cpp 2>&1 &&
           clang++ -std=c++20 -O1 -g -fsanitize=address,undefined -o scratch/bin/08_test_san $dir/test.cpp 2>&1); then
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
files=(scratch/instances/quick/mixed_500.in scratch/instances/quick/loose_500.in
       scratch/instances/quick/mixed_9.in
       $dev/gain_block-chains-full-loose_n200_s1022.in $dev/gain_sparse-layers-pinned-tight_n200_s1023.in
       $dev/gain_uniform-local-narrow-edge_n200_s1024.in $dev/cost_uniform-chains-full-tight_n200_s1065.in
       $dev/cost_uniform-local-pinned-exact_n200_s1068.in $dev/mixed_uniform-many-full-edge_n200_s1159.in
       $dev/mixed_corr-pairs-wide-tight_n100_s1152.in $dev/risk_block-none-mixed-tight_n200_s1115.in
       $dev/cost_uniform-none-mixed-edge_n100_s1062.in samples/01.in samples/02.in)
status=PASS
for f in "${files[@]}"; do
    for run in "08_test 30000" "08_test_san 3000"; do
        read -r bin steps <<< "$run"
        if res=$(scratch/bin/$bin "$steps" < "$f" 2>&1) && [[ $res =~ ^(ok|skip)\  && $res != *$'\n'* ]]; then :; else status=FAIL; fi
        echo "$bin $(basename "$f"): $res"
    done
done
echo $status
[ $status = PASS ]
