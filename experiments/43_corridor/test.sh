#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
plain=instances/plain
width=$OUT/test/width
rm -rf "$width"
mkdir -p "$width"
uv run tools/widen.py "$plain/plain_uniform-none-narrow-edge_n300_s3116.in" 3116 "$width" 5 10 40 160 > /dev/null
small=(instances/small/*.in)
large=("${TEST_FILES[@]}"
       $plain/plain_uniform-local-pinned-tight_n500_s3142.in $plain/plain_uniform-many-mixed-tight_n500_s3166.in
       $plain/plain_safe-pairs-wide-edge_n500_s3172.in $plain/plain_uniform-none-full-exact_n300_s3026.in
       $plain/plain_block-chains-pinned-mid_n150_s3156.in $plain/plain_uniform-none-full-tight_n150_s3018.in
       "$width"/*.in)
{
    for f in "${small[@]}"; do echo "o2 $f exact 2"; done
    for ((k = 0; k < ${#small[@]}; k += 10)); do echo "san ${small[k]} exact 1"; done
    for f in $(awk -F'\t' '$4 == 20 { print $1 }' instances/dev/manifest.tsv); do
        echo "o2 instances/dev/$f exact 10"
        echo "san instances/dev/$f exact 2"
    done
    for f in "${large[@]}"; do echo "o2 $f large 0.3"; done
    for ((k = 0; k < ${#large[@]}; k += 4)); do echo "san ${large[k]} large 0.1"; done
} | test_cpp experiments/43_corridor/test.cpp 43_test
