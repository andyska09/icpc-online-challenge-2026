#!/usr/bin/env bash
set -uo pipefail
src=/Users/ondrej/workspace/competitions/icpc-online/experiments/04_plain_search
root=/Users/ondrej/workspace/competitions/icpc-online
M="$src/mutants"
cp "$src/check.cpp" "$M/"
i=0
while IFS='#' read -r from to; do
    i=$((i + 1))
    sed "s/$from/$to/" "$src/main.cpp" > "$M/main.cpp"
    if cmp -s "$src/main.cpp" "$M/main.cpp"; then echo "mutant $i not applied"; continue; fi
    g++-14 -std=c++20 -O2 -Wno-return-type -o "$M/c" "$M/check.cpp" 2>/dev/null
    result=$("$M/c" moves 2000 3 "$root"/samples/*.in "$root"/scratch/01_points_bound/instances/00[0-4]*.in "$root"/scratch/instances/dev/*_n50_*.in 2>/dev/null | sed -n 2p)
    echo "mutant $i ($from): $result"
done <<'EOF'
st.pos\[s\] <= j#st.pos[s] < j
t + len_y > hi#t + len_y >= hi
e += R\[p \* n + y0\] - R\[p \* n + x0\]#e += 0
+ O\[b\] \* pin\[a\] - O\[a\] \* pin\[b\]#+ O[b] * pin[a]
if (j > hi\[a\] || i < lo\[b\])#if (j > hi[a])
pre_p\[k + 1\] = pre_p\[k\] + pin\[a\]#pre_p[k + 1] = pre_p[k] + O[a]
if (len_x <= len_y) {#if (len_x < 0) {
if (st.pos\[p\] >= i) return false#if (st.pos[p] > j) return false
lo\[v\] = max(lo\[v\], lo\[u\] + 1)#lo[v] = max(lo[v], lo[u] + 2)
if (st.pos\[p\] >= i \&\& st.pos\[p\] <= j)#if (st.pos[p] > i \&\& st.pos[p] <= j)
EOF
