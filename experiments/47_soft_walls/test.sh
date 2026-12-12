#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
build 47_test experiments/47_soft_walls/test.cpp
build_san 47_test_san experiments/47_soft_walls/test.cpp
small=$(awk -F'\t' 'NR > 1 && $4 <= 200 && NR % 3 == 0 { print "instances/dev/" $1 }' instances/dev/manifest.tsv)
large=$(ls instances/plain/*n500*.in | grep -v -- -none-full- | awk 'NR % 2 == 0')
status=PASS
for args in "1500 $small samples/01.in samples/02.in $(ls instances/small/*.in | head -40)" "800 $large"; do
    scratch/bin/47_test $args > "$OUT/test.txt" 2>&1 || true
    tail -3 "$OUT/test.txt"
    tail -1 "$OUT/test.txt" | grep -qx PASS || status=FAIL
done
UBSAN_OPTIONS=halt_on_error=1 scratch/bin/47_test_san 300 "${TEST_FILES[@]}" > "$OUT/san.txt" 2>&1 || true
reports=$(grep -c -E 'ERROR|runtime error' "$OUT/san.txt" || true)
echo "sanitizer build: $reports reports"
[ "$reports" = 0 ] || status=FAIL
git show 8fdffad:solver/main.cpp > "$OUT/best_8fdffad.cpp"
build 47_fake_best "$OUT/best_8fdffad.cpp" -include tools/fake_clock.hpp
build 47_fake_soft experiments/47_soft_walls/main.cpp -include tools/fake_clock.hpp
same=0 changed=0 wrong=0
for f in instances/plain/*.in instances/pins/*n150*.in samples/*.in; do
    best=$(scratch/bin/47_fake_best 0.004 300 12 1 1 1000 4 50 1 < "$f")
    soft=$(scratch/bin/47_fake_soft 0.004 300 12 1 1 1000 4 50 1 < "$f")
    acts=$(basename "$f" .in | awk -F_ '{ split($2, v, "-"); print (v[3] != "" && v[3] != "full" && !(v[2] == "none" && v[3] == "pinned")) }')
    if [ "$best" = "$soft" ]; then same=$((same + 1)); else changed=$((changed + 1)); fi
    if [ "$acts" = 0 ] && [ "$best" != "$soft" ]; then wrong=$((wrong + 1)); echo "changed where the soft walls do not act: $f"; fi
done
echo "fixed work: same order $same, changed $changed, changed where the soft walls do not act $wrong"
[ "$wrong" = 0 ] || status=FAIL
echo $status
[ $status = PASS ]
