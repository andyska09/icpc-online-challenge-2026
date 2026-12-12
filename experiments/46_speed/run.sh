#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
SETS="instances/plain instances/judge_like" MIN_N=0
here=experiments/46_speed
git show 8fdffad:solver/main.cpp > "$OUT/base.cpp"
uv run tools/locked.py bash $here/test.sh
for name in base fast; do
    source_file=$OUT/base.cpp
    [ $name = fast ] && source_file=$here/main.cpp
    build 46_$name "$source_file"
    sed -e 's/for (ll& it = MOVES = 0;; ++it) {/& ++count::iterations;/' -e 's/^\( *\)++count\[1\];/&\1++count::chains;/' "$source_file" > "$OUT/${name}_count.cpp"
    build 46_count_$name "$OUT/${name}_count.cpp" -include $here/count.hpp
done
if [ ! -f "$OUT/moves.txt" ]; then
    for f in instances/plain/*_n[35]00_*.in; do echo "base $f fast $f"; done | uv run tools/locked.py xargs -P 8 -n 2 sh -c \
        'echo "$0 $(basename "$1" .in) $("scratch/bin/46_count_$0" 4.3 300 12 0 < "$1" 2>&1 >/dev/null)"' > "$OUT/moves.txt"
fi
build 46_prof_base "$OUT/base.cpp" -g -include $here/prof.hpp
if [ ! -d "$OUT/base_profile" ]; then
    mkdir -p "$OUT/base_profile"
    ls instances/plain/*_n500_*.in | uv run tools/locked.py xargs -P 8 -I {} sh -c \
        'PROF_OUT="$0/$(basename "$1" .in).prof" scratch/bin/46_prof_base 4.3 < "$1" > /dev/null' "$OUT/base_profile" {}
fi
BIN=46_base BASE=4.3 sweep base
BIN=46_base BASE=8.6 sweep base_long
BIN=46_fast BASE=4.3 sweep fast
against base fast base_long
uv run $here/table.py "$OUT"
