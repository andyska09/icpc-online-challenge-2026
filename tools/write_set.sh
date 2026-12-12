#!/usr/bin/env bash
if [ $# -ne 1 ]; then
    echo "usage: PLAN | bash tools/write_set.sh DIR" >&2
    echo "PLAN has one line for each instance: FAMILY VARIANT N SEED. DIR gets the instances of tools/gen.py and manifest.tsv." >&2
    echo "DIR is deleted first. An instance that tools/gen.py cannot write is left out, with a line on stderr." >&2
    exit 2
fi
source "$(dirname "$0")/lib.sh"
dir=$1
build random_valid tools/random_valid.cpp
rm -rf "$dir"
mkdir -p "$dir"
xargs -P 4 -L 1 sh -c 'uv run tools/gen.py "$0" "$1" "$2" "$3" "'"$dir"'/$0_$1_n$2_s$3" || echo "cannot write $0 $1 N=$2 seed $3" >&2' > "$dir/manifest.body"
{ printf 'file\tfamily\tvariant\tN\tM\tbudget\tseed\n'; sort "$dir/manifest.body"; } > "$dir/manifest.tsv"
rm "$dir/manifest.body"
