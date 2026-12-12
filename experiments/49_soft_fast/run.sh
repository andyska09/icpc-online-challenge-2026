#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
here=experiments/49_soft_fast
BOTH="plain:block-chains-pinned-mid plain:corr-pairs-wide-tight plain:safe-pairs-wide-edge plain:sparse-layers-pinned-edge
      plain:uniform-layers-pinned-edge plain:uniform-local-pinned-tight plain:uniform-many-mixed-tight
      gain:block-pairs-wide-mid gain:uniform-many-mixed-tight gain:sparse-layers-pinned-tight gain:uniform-local-narrow-edge
      cost:block-pairs-wide-edge cost:block-layers-mixed-mid cost:uniform-local-pinned-exact cost:corr-pairs-wide-mid
      risk:block-pairs-wide-mid risk:uniform-many-mixed-tight risk:block-chains-pinned-mid risk:uniform-local-narrow-loose
      mixed:block-pairs-wide-edge mixed:block-layers-pinned-mid mixed:sparse-local-wide-mid mixed:corr-pairs-wide-tight
      plain:sparse-layers-mixed-loose plain:needle-chains-narrow-mid plain:safe-many-pinned-loose plain:corr-layers-narrow-exact
      plain:uniform-chains-wide-loose plain:block-local-mixed-edge plain:uniform-pairs-narrow-tight"
plan_both() {
    local seed=60000 cell n copy
    for cell in $BOTH; do
        for n in 150 300 500; do
            for copy in 1 2; do
                echo "${cell//:/ } $n $seed"
                seed=$((seed + 1))
            done
        done
    done
}
[ -f instances/both/manifest.tsv ] || plan_both | uv run tools/locked.py bash tools/write_set.sh instances/both
uv run tools/locked.py bash $here/test.sh
BIN=49_soft MIN_N=0 BASE="4.3 300 12 1 1 1000 4 50 1"
build $BIN $here/main.cpp
SETS=instances/both
for set in plain judge_like dev holdout mirror mirror2; do
    dir=$OUT/sets/$set
    mkdir -p "$dir"
    awk -F'\t' 'NR == 1 || (split($3, v, "-") && v[2] != "none" && v[3] != "full")' "instances/$set/manifest.tsv" > "$dir/manifest.tsv"
    awk -F'\t' 'NR > 1 { print $1 }' "$dir/manifest.tsv" | while read -r file; do ln -sf "$PWD/instances/$set/$file" "$dir/$file"; done
    SETS+=" $dir"
done
sweep off 0
sweep on 1
sweep off2 0
sweep on2 1
mean_of off_mean off off2
mean_of on_mean on on2
uv run $here/table.py "$OUT"
