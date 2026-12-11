#!/usr/bin/env bash
set -uo pipefail
dir="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$dir/../.." && pwd)"
m="$dir/mutants"
mkdir -p "$m"
cp "$dir/check.cpp" "$m/"
files=("$root"/samples/*.in "$root"/scratch/01_points_bound/instances/00[0-4]*.in "$root"/scratch/instances/dev/*_n50_*.in
       "$root"/scratch/instances/dev/*_n100_*.in "$dir"/stress/pinned_50[1-4].in "$dir"/stress/max_edges_50[1-4].in)
i=0
while IFS='#' read -r from to; do
    i=$((i + 1))
    sed "s/$from/$to/" "$dir/main.cpp" > "$m/main.cpp"
    if cmp -s "$dir/main.cpp" "$m/main.cpp"; then echo "mutant $i not applied"; continue; fi
    g++-14 -std=c++20 -O2 -Wno-return-type -o "$m/c" "$m/check.cpp" 2>/dev/null
    walk=$("$m/c" walk 1000 3 "${files[@]}" 2>"$m/walk.err" | tail -1)
    arcs=$("$m/c" arcs "${files[@]}" 2>/dev/null | tail -1)
    echo "mutant $i ($from): walk ${walk:-crash}, arcs ${arcs:-crash}; first report: $(head -1 "$m/walk.err" | cut -c1-90)"
done <<'EOF'
st.prev_set(st.stuck_hi\[len - 1\], i - 1)#st.prev_set(st.stuck_hi[0], i - 1)
st.next_set(st.stuck_lo\[len - 1\], end + 1)#st.next_set(st.stuck_lo[len - 1], end + 2)
first = max(first, st.pos\[p\] + 1)#first = max(first, st.pos[p])
last = min(last, st.pos\[s\] - len)#last = min(last, st.pos[s] - 1)
first = max(first, lo\[x\] - (t - i))#first = max(first, lo[x])
l = k - lo\[a\] <= s#l = k - lo[a] < s
h = hi\[a\] - k <= s#h = hi[a] - k < s
bits\[w\] >> (from \& 63) << (from \& 63) : bits#bits[w] : bits
63 - countl_zero(b)#countr_zero(b)
if (!has(far, u, v)) direct.push_back(v)#direct.push_back(v)
mine\[w\] = beyond\[w\]#mine[w] = 0
!has(far, a, b) \&\&#!has(reach, a, b) \&\&
max(lo\[a\], lo\[b\] - 1)#max(lo[a], lo[b])
!has(reach, b, a)#true
EOF
