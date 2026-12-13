#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
build 50_test experiments/50_drag_moves/test.cpp
build_san 50_test_san experiments/50_drag_moves/test.cpp
small=$(awk -F'\t' 'NR > 1 && $4 <= 200 && $5 > 0 { print "instances/dev/" $1 }' instances/dev/manifest.tsv)
large=$(awk -F'\t' 'NR > 1 && $4 == 500 && $5 > 0 { print "instances/plain/" $1 }' instances/plain/manifest.tsv)
status=PASS
for args in "1500 $small samples/01.in samples/02.in $(ls instances/small/*.in | head -60)" "1500 $large"; do
    scratch/bin/50_test $args > "$OUT/test.txt" 2>&1 || true
    tail -3 "$OUT/test.txt"
    tail -1 "$OUT/test.txt" | grep -qx PASS || status=FAIL
done
UBSAN_OPTIONS=halt_on_error=1 scratch/bin/50_test_san 300 "${TEST_FILES[@]}" $(echo "$large" | awk 'NR % 4 == 0') > "$OUT/san.txt" 2>&1 || true
reports=$(grep -c -E 'ERROR|runtime error' "$OUT/san.txt" || true)
echo "sanitizer build: $reports reports, $(tail -1 "$OUT/san.txt")"
[ "$reports" = 0 ] && tail -1 "$OUT/san.txt" | grep -qx PASS || status=FAIL
git show 004c813:solver/main.cpp > "$OUT/best_004c813.cpp"
build 50_fake_best "$OUT/best_004c813.cpp" -include tools/fake_clock.hpp
build 50_fake_drag experiments/50_drag_moves/main.cpp -include tools/fake_clock.hpp
ls instances/plain/*.in instances/judge_like/*.in instances/pins/*n150*.in samples/*.in | xargs -P 8 -n 1 sh -c '
    base="300 12 1 1 1000 4 50 1"
    best=$(scratch/bin/50_fake_best 0.004 $base < "$0")
    off=$(scratch/bin/50_fake_drag 0.004 $base 0 < "$0")
    on=$(scratch/bin/50_fake_drag 0.004 $base 30 32 < "$0")
    edges=$(awk "NR == 1 { n = \$1 } NR == 3 * n + 2 { print \$1; exit }" "$0")
    [ "$best" = "$off" ] || echo "wrong: share 0 changes the order: $0"
    [ "$edges" != 0 ] || [ "$best" = "$on" ] || echo "wrong: changed without precedence: $0"
    [ "$best" = "$on" ] && echo same || echo changed' > "$OUT/fixed.txt"
grep wrong "$OUT/fixed.txt" || true
wrong=$(grep -c wrong "$OUT/fixed.txt" || true)
echo "fixed work: share 30 gives the same order on $(grep -cx same "$OUT/fixed.txt") instances and another on $(grep -cx changed "$OUT/fixed.txt"), wrong $wrong"
[ "$wrong" = 0 ] || status=FAIL
echo $status
[ $status = PASS ]
