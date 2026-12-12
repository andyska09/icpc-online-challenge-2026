#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
here=experiments/43_corridor
out_dir=scratch/43_corridor/test
mkdir -p "$out_dir"
if ! out=$(g++-14 -std=c++20 -O2 -Wall -Wextra -o "$out_dir/test" "$here/test.cpp" 2>&1 &&
           clang++ -std=c++20 -O1 -g -fsanitize=address,undefined -o "$out_dir/test_san" "$here/test.cpp" 2>&1); then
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
plain=scratch/instances/plain
dev=scratch/instances/dev
width=$out_dir/width
rm -rf "$width"
mkdir -p "$width"
uv run experiments/42_width_sweep/widen.py "$plain/plain_uniform-none-narrow-edge_n300_s3116.in" 3116 "$width" 5 10 40 160 > /dev/null
status=PASS
count=0
run() {
    local bin=$1 mode=$2 arg=$3 f=$4 res
    if res=$("$out_dir/$bin" "$mode" "$arg" < "$f" 2>&1) && [[ $res =~ ^(ok|skip)\  && $res != *$'\n'* ]]; then
        count=$((count + 1))
    else
        status=FAIL
        echo "$bin $mode $(basename "$f"): $res"
    fi
}
small=(scratch/instances/small/*.in)
for f in "${small[@]}"; do run test exact 2 "$f"; done
for ((k = 0; k < ${#small[@]}; k += 10)); do run test_san exact 1 "${small[k]}"; done
for f in $(awk -F'\t' '$4 == 20 { print $1 }' "$dev/manifest.tsv"); do
    run test exact 10 "$dev/$f"
    run test_san exact 2 "$dev/$f"
done
echo "exact: $count runs"
large=($dev/gain_sparse-layers-pinned-tight_n200_s1023.in $dev/cost_uniform-chains-full-tight_n200_s1065.in
       $dev/cost_uniform-local-pinned-exact_n100_s1059.in $dev/mixed_corr-none-mixed-mid_n200_s1157.in
       $dev/risk_uniform-many-mixed-tight_n200_s1111.in $dev/mixed_corr-pairs-wide-tight_n100_s1152.in
       $dev/gain_block-none-mixed-exact_n100_s1016.in $dev/risk_block-chains-pinned-mid_n200_s1112.in
       $dev/cost_block-layers-mixed-mid_n100_s1057.in $dev/gain_uniform-local-narrow-edge_n200_s1024.in
       $plain/plain_uniform-local-pinned-tight_n500_s3142.in $plain/plain_uniform-many-mixed-tight_n500_s3166.in
       $plain/plain_safe-pairs-wide-edge_n500_s3172.in $plain/plain_uniform-none-full-exact_n300_s3026.in
       $plain/plain_block-chains-pinned-mid_n150_s3156.in $plain/plain_uniform-none-full-tight_n150_s3018.in
       "$width"/*.in samples/01.in samples/02.in)
for f in "${large[@]}"; do
    run test large 0.3 "$f"
done
for ((k = 0; k < ${#large[@]}; k += 4)); do run test_san large 0.1 "${large[k]}"; done
echo "all: $count runs"
echo $status
[ $status = PASS ]
