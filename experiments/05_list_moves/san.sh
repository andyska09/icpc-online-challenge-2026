#!/usr/bin/env bash
set -uo pipefail
dir="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$dir/../.." && pwd)"
out="$dir/san"
mkdir -p "$out"
clang++ -std=c++20 -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -o "$root/scratch/bin/05_lists_san" "$dir/main.cpp" 2>&1 \
    | grep -v "overriding deployment version"
export ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 root out
one() {
    local args=$1 file=$2 base
    base="$out/$(echo "$args" | tr ' ' '_')_$(basename "$file" .in)"
    "$root/scratch/bin/05_lists_san" 0.3 $args < "$root/$file" > "$base.out" 2> "$base.err"
    local code=$? valid
    valid=$("$root/scratch/bin/local_scorer" "$root/$file" "$base.out" | sed -n 's/^valid: //p')
    echo "$code ${valid:-none} $(wc -c < "$base.err" | tr -d ' ') $args $file"
}
export -f one
for args in "0.3 0.001 8 0 1 0" "0.3 0.001 8 50 1 0" "0.3 0.001 8 50 1 1" "0.3 0.001 8 50 0 1"; do
    while read -r file; do printf '%s\0%s\0' "$args" "$file"; done < "$dir/san_list.txt"
done | xargs -0 -n 2 -P 2 bash -c 'one "$0" "$1"' > "$out/results.txt"
awk '$1 != 0 || $2 != "yes" || $3 != 0' "$out/results.txt"
echo "runs $(wc -l < "$out/results.txt"), bad $(awk '$1 != 0 || $2 != "yes" || $3 != 0' "$out/results.txt" | wc -l)"
