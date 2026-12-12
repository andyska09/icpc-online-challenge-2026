#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/44_combined
pins=$out/pins
mkdir -p "$pins" scratch/bin
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/44_combined experiments/44_combined/main.cpp 2> >(grep -v 'overriding deployment version' >&2)
if [ ! -f "$pins/manifest.tsv" ]; then
    seed=7000
    for shape in uniform block sparse corr safe needle; do
        for budget in loose mid edge tight exact; do
            for n in 150 300 500; do
                echo "plain $shape-none-pinned-$budget $n $seed"
                seed=$((seed + 1))
            done
        done
    done | xargs -P 4 -L 1 sh -c 'uv run tools/gen.py "$0" "$1" "$2" "$3" "'"$pins"'/$0_$1_n$2_s$3"' > "$pins/manifest.body"
    { printf 'file\tfamily\tvariant\tN\tM\tbudget\tseed\n'; sort "$pins/manifest.body"; } > "$pins/manifest.tsv"
    rm "$pins/manifest.body"
fi
sets=(scratch/instances/plain scratch/instances/dev scratch/instances/holdout "$pins")
run() {
    local name=$1
    shift
    for dir in "${sets[@]}"; do
        local set
        set=$(basename "$dir")
        [ -f "$out/${name}_$set.tsv" ] && continue
        uv run tools/evaluate.py scratch/bin/44_combined "$dir" "$out/${name}_$set.tsv" -- 4.3 300 12 1 1 1000 4 "$@" > "$out/${name}_$set.log"
        echo "$name on $set: $(grep -E '^(zero-point|longest)' "$out/${name}_$set.log" | tr '\n' ' ')"
    done
}
run off 0 0
run on 50 1
uv run experiments/44_combined/gates.py "${sets[@]}" > "$out/gates.tsv"
uv run experiments/44_combined/table.py "$out"
