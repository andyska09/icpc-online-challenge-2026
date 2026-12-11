#!/usr/bin/env bash
set -euo pipefail
d=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$d/../.." && pwd)
bin=$root/scratch/bin
mode=${1:-all}

build() { "$@" 2>&1 | grep -v 'overriding deployment version' || true; }
build g++-14 -std=c++20 -O2 -Wall -Wextra -o "$bin/02_solver" "$root/solver/main.cpp"
build clang++ -std=c++20 -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -o "$bin/02_solver_san" "$root/solver/main.cpp"
build g++-14 -std=c++20 -O2 -Wall -Wextra -o "$bin/02_gen" "$root/tools/gen_legal.cpp"
[ -x "$bin/local_scorer" ] || build g++-14 -std=c++17 -O2 -o "$bin/local_scorer" "$root/local_scorer.cpp"

classes="small_brute:1700 loose:1000 random_tight:1500 smith_tight:1500 locopt_tight:1500 pinned:500 max_edges:500 degenerate:1000 format:500 n500:300"
cases() {
    for c in $classes; do
        for ((s = 1; s <= ${c##*:}; s++)); do echo "${c%%:*} $s"; done
    done
}

export UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1
if [ "$mode" = o2 ] || [ "$mode" = all ]; then
    rm -f "$d/results_o2.txt"
    cases | xargs -P 3 -n 2 bash "$d/one.sh" "$bin/02_solver" "$d/results_o2.txt"
fi
if [ "$mode" = san ] || [ "$mode" = all ]; then
    rm -f "$d/results_san.txt"
    cases | awk '$2 % 5 == 0' | xargs -P 3 -n 2 bash "$d/one.sh" "$bin/02_solver_san" "$d/results_san.txt"
fi

for f in "$d"/results_o2.txt "$d"/results_san.txt; do
    [ -f "$f" ] || continue
    echo "== $(basename "$f")"
    awk '{ n[$1]++; ok[$1] += ($5 == "yes" && $3 == 0 && $6 == 0); if ($4 > t[$1]) t[$1] = $4 }
         END { printf "%-14s %6s %6s %8s\n", "class", "cases", "valid", "max_s"
               for (c in n) printf "%-14s %6d %6d %8.3f\n", c, n[c], ok[c], t[c] }' "$f"
done
