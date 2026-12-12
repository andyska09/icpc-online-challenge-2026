#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
dev=instances/dev
files=($dev/gain_sparse-layers-pinned-tight_n200_s1023.in $dev/cost_uniform-local-pinned-exact_n100_s1059.in
       $dev/mixed_block-layers-pinned-mid_n500_s1176.in $dev/risk_block-chains-pinned-mid_n200_s1112.in
       $dev/cost_block-layers-mixed-mid_n100_s1057.in $dev/gain_uniform-many-mixed-tight_n200_s1021.in
       $dev/gain_block-none-mixed-exact_n100_s1016.in $dev/mixed_corr-none-mixed-mid_n350_s1166.in
       $dev/cost_block-pairs-wide-edge_n200_s1064.in $dev/mixed_sparse-local-wide-mid_n200_s1160.in
       $dev/risk_uniform-local-narrow-loose_n100_s1105.in $dev/cost_uniform-chains-full-tight_n200_s1065.in
       samples/01.in samples/02.in)
for f in "${files[@]}"; do
    echo "o2 $f 20000"
    echo "san $f 2000"
done | test_cpp experiments/38_hop_moves/test.cpp 38_test
