#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
src=experiments/40_reach_lists
out_dir=scratch/40_reach_lists/test
mkdir -p "$out_dir"
fake=(-include "$src/fake_clock.hpp")
if ! out=$(g++-14 -std=c++20 -O2 -Wall -Wextra -o "$out_dir/test" "$src/test.cpp" 2>&1 &&
           clang++ -std=c++20 -O1 -g -fsanitize=address,undefined -o "$out_dir/test_san" "$src/test.cpp" 2>&1 &&
           g++-14 -std=c++20 -O2 -Wall -Wextra "${fake[@]}" -o "$out_dir/fake_best" solver/main.cpp 2>&1 &&
           g++-14 -std=c++20 -O2 -Wall -Wextra "${fake[@]}" -o "$out_dir/fake_reach" "$src/main.cpp" 2>&1); then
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
files=($dev/gain_sparse-layers-pinned-tight_n200_s1023.in $dev/gain_uniform-local-narrow-edge_n200_s1024.in
       $dev/cost_uniform-chains-full-tight_n200_s1065.in $dev/cost_uniform-local-pinned-exact_n100_s1059.in
       $dev/mixed_uniform-many-full-edge_n100_s1150.in $dev/mixed_corr-none-mixed-mid_n200_s1157.in
       $dev/cost_block-layers-mixed-mid_n100_s1057.in $dev/risk_block-chains-pinned-mid_n200_s1112.in
       $dev/risk_uniform-many-mixed-tight_n200_s1111.in $dev/mixed_corr-pairs-wide-tight_n100_s1152.in
       $dev/gain_block-none-mixed-exact_n100_s1016.in $dev/cost_block-none-full-tight_n200_s1069.in
       $dev/cost_block-none-full-tight_n500_s1087.in samples/01.in samples/02.in)
status=PASS
for f in "${files[@]}"; do
    for run in "test 6" "test_san 1"; do
        read -r bin states <<< "$run"
        if res=$("$out_dir/$bin" "$states" < "$f" 2>&1) && [[ $res =~ ^(ok|skip)\  && $res != *$'\n'* ]]; then :; else status=FAIL; fi
        echo "$bin $(basename "$f"): $res"
    done
done
args=(0.004 300 12 1 1 1000 4)
differ=0
for f in "${files[@]}"; do
    best=$("$out_dir/fake_best" "${args[@]}" < "$f")
    for size in 8 12; do
        off=$("$out_dir/fake_reach" "${args[@]}" 0 20 "$size" < "$f")
        if [ "$size" = 8 ] && [ "$off" != "$best" ]; then status=FAIL; echo "fixed work, REACH 0 differs from the best solver: $(basename "$f")"; fi
        for reach in 1 3; do
            order=$("$out_dir/fake_reach" "${args[@]}" "$reach" 20 "$size" < "$f")
            if [[ $f == *none-full* ]] && [ "$order" != "$off" ]; then status=FAIL; echo "fixed work, REACH $reach differs from REACH 0 without constraints: $(basename "$f") size $size"; fi
            [ "$order" = "$off" ] || differ=$((differ + 1))
        done
    done
done
echo "fixed work: REACH 1 and 3 give another order in $differ of $((4 * ${#files[@]})) runs"
echo $status
[ $status = PASS ]
