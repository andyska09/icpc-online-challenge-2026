#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
out=$OUT/test
mkdir -p "$out"
git show 8fdffad:solver/main.cpp > "$out/base.cpp"
build 46_fake_base "$out/base.cpp" -include tools/fake_clock.hpp
build 46_fake_fast experiments/46_speed/main.cpp -include tools/fake_clock.hpp
plain=instances/plain
files=($(for kind in uniform-none-full-edge block-chains-pinned-mid uniform-none-pinned-edge sparse-layers-pinned-edge \
                     uniform-many-mixed-tight uniform-chains-full-edge uniform-none-full-exact uniform-none-narrow-edge \
                     corr-pairs-wide-tight uniform-layers-full-edge; do ls $plain/plain_${kind}_n500_*.in | head -1; done)
       $plain/plain_uniform-local-pinned-tight_n300_s3140.in $plain/plain_safe-pairs-wide-edge_n150_s3168.in
       $plain/plain_uniform-none-mixed-edge_n300_s3128.in instances/judge_like/plain_block-chains-pinned-mid_n300_s4084.in
       "${TEST_FILES[@]}" instances/small/0000_free.in instances/small/0499_tight_ties.in)
run() {
    for f in "${files[@]}"; do
        for limit in "$@"; do echo "$f $limit"; done
    done | xargs -P 8 -n 2 sh -c 'n=$(basename "$0" .in)_$1; for v in base fast; do scratch/bin/46_fake_$v "$1" < "$0" > "'"$out"'/$n.$v"; done'
}
run 0.004 0.03
status=PASS same=0
for f in "${files[@]}"; do
    for limit in 0.004 0.03; do
        n=$(basename "$f" .in)_$limit
        if [ -s "$out/$n.base" ] && cmp -s "$out/$n.base" "$out/$n.fast"; then same=$((same + 1)); else status=FAIL; echo "the orders differ: $n"; fi
    done
done
echo "fixed work on ${#files[@]} instances at two limits: $same of $((2 * ${#files[@]})) orders are the same"
echo $status
[ $status = PASS ]
