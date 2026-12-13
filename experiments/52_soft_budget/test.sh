#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
here=experiments/52_soft_budget
out=$OUT/test
mkdir -p "$out"
bash $here/count.sh "$out/count.cpp"
build 52_test $here/test.cpp -DSOLVER="\"$PWD/$out/count.cpp\""
build_san 52_test_san $here/test.cpp -DSOLVER="\"$PWD/$out/count.cpp\""
tiny=(instances/small/*.in)
small=$(awk -F'\t' 'NR > 1 && $4 <= 200 && NR % 3 == 0 { print "instances/dev/" $1 }' instances/dev/manifest.tsv)
large=$(ls instances/plain/*n500*.in | awk 'NR % 3 == 0')
status=PASS
for args in "1500 $small samples/01.in samples/02.in ${tiny[*]:0:40}" "3000 $large"; do
    scratch/bin/52_test $args > "$out/walk.txt" 2>&1 || true
    tail -3 "$out/walk.txt"
    tail -1 "$out/walk.txt" | grep -qx PASS || status=FAIL
done
UBSAN_OPTIONS=halt_on_error=1 scratch/bin/52_test_san 300 "${TEST_FILES[@]}" > "$out/san.txt" 2>&1 || true
reports=$(grep -c -E 'ERROR|runtime error' "$out/san.txt" || true)
echo "sanitizer build: $reports reports"
[ "$reports" = 0 ] || status=FAIL

git show 004c813:solver/main.cpp > "$out/best_004c813.cpp"
build 52_fake_best "$out/best_004c813.cpp" -include tools/fake_clock.hpp
build 52_fake_soft $here/main.cpp -include tools/fake_clock.hpp
build 52_fake_count "$out/count.cpp" -include tools/fake_clock.hpp
files=(instances/plain/*.in instances/mirror/*.in samples/*.in "${TEST_FILES[@]}" "${tiny[@]:0:20}")
printf '%s\n' "${files[@]}" | xargs -P 8 -n 1 sh -c 'n=$(echo "$0" | tr / _) o='"$out"' soft="0.01 1 50 1.05"
    scratch/bin/52_fake_best 0.01 < "$0" > "$o/$n.best"
    scratch/bin/52_fake_count 0.01 0 < "$0" > "$o/$n.off" 2> /dev/null
    scratch/bin/52_fake_count $soft < "$0" > "$o/$n.on" 2> "$o/$n.over"
    scratch/bin/52_fake_soft $soft < "$0" > "$o/$n.plain"'
same_off=0 same_on=0 changed=0 valid=0
for f in "${files[@]}"; do
    n=$(echo "$f" | tr / _)
    over=$(awk '{ print $3 }' "$out/$n.over")
    if [ -s "$out/$n.best" ] && cmp -s "$out/$n.best" "$out/$n.off"; then same_off=$((same_off + 1)); else status=FAIL; echo "soft mode off, the orders differ: $f"; fi
    cmp -s "$out/$n.on" "$out/$n.plain" || { status=FAIL; echo "the count build changes the order: $f"; }
    if cmp -s "$out/$n.best" "$out/$n.on"; then same_on=$((same_on + 1)); elif [ "$over" = 0 ]; then status=FAIL; echo "never over the budget, but the orders differ: $f"; else changed=$((changed + 1)); fi
    if scratch/bin/local_scorer "$f" "$out/$n.on" | grep -qx 'valid: yes'; then valid=$((valid + 1)); else status=FAIL; echo "not valid: $f"; fi
done
echo "fixed work on ${#files[@]} instances: soft mode off, the same order on $same_off; soft mode on, the same order on $same_on, changed on $changed that went over the budget; valid $valid"
echo $status
[ $status = PASS ]
