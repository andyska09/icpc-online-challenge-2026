#!/usr/bin/env bash
if [ $# -ne 1 ]; then
    echo "usage: bash count.sh OUT.cpp" >&2
    echo "OUT.cpp is main.cpp that prints to stderr: the moves that pass the search but go over the limit on the Cost, the moves that the search takes, and 1 if an order goes over the budget." >&2
    exit 2
fi
perl -pe '
s/^using ll = long long;\n/$&long long REFUSED = 0, ACCEPTED = 0, OVER = 0;\n/;
s/^(\s*)if \(st\.C \+ c > CAP\) continue;/${1}if (st.C + c > CAP) { const Delta dd = k < 0 ? swap_change(st, i, j, c) : block_change(st, i, j, k, c); REFUSED += search_value(st.G + dd.g, st.E + dd.e, st.C + dd.c) - cur >= temp * log_u[r & 65535] && (k < 0 ? swap_valid(st, i, j) : sure || block_valid(st, i, j, k)); continue; }/;
s/^(\s*)\+\+done\[from_list\];/${1}++done[from_list], ++ACCEPTED;/;
s/^(\s*)const int kind = int\(\(r >> 16\) % 100\);\n/$&${1}OVER |= st.C > B;\n/;
s/^(\s*)st\.G \+= sign \* d\.g, st\.E \+= sign \* d\.e, st\.C \+= sign \* d\.c;\n/$&${1}OVER |= st.C > B;\n/;
s/^    string out;\n/    fprintf(stderr, "%lld %lld %lld\\n", REFUSED, ACCEPTED, OVER);\n$&/;
' "$(dirname "$0")/main.cpp" > "$1"
[ "$(diff "$(dirname "$0")/main.cpp" "$1" | grep -c '^>')" = 6 ] || { echo "count.sh: the patch does not fit main.cpp" >&2; exit 1; }
