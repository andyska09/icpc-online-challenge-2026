#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
files=("${TEST_FILES[@]}" instances/dev/cost_block-none-full-tight_n200_s1069.in instances/dev/cost_block-none-full-tight_n500_s1087.in)
status=PASS
for f in "${files[@]}"; do
    echo "o2 $f 6"
    echo "san $f 1"
done | test_cpp experiments/40_reach_lists/test.cpp 40_test || status=FAIL
build 40_fake_best solver/main.cpp -include tools/fake_clock.hpp
build 40_fake_reach experiments/40_reach_lists/main.cpp -include tools/fake_clock.hpp
args=(0.004 300 12 1 1 1000 4)
differ=0
for f in "${files[@]}"; do
    best=$(scratch/bin/40_fake_best "${args[@]}" < "$f")
    for size in 8 12; do
        off=$(scratch/bin/40_fake_reach "${args[@]}" 0 20 "$size" < "$f")
        if [ "$size" = 8 ] && [ "$off" != "$best" ]; then status=FAIL; echo "fixed work, REACH 0 differs from the best solver: $(basename "$f")"; fi
        for reach in 1 3; do
            order=$(scratch/bin/40_fake_reach "${args[@]}" "$reach" 20 "$size" < "$f")
            if [[ $f == *none-full* ]] && [ "$order" != "$off" ]; then status=FAIL; echo "fixed work, REACH $reach differs from REACH 0 without constraints: $(basename "$f") size $size"; fi
            [ "$order" = "$off" ] || differ=$((differ + 1))
        done
    done
done
echo "fixed work: REACH 1 and 3 give another order in $differ of $((4 * ${#files[@]})) runs"
echo $status
[ $status = PASS ]
