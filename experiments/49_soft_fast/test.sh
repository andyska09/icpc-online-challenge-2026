#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
here=experiments/49_soft_fast
out=$OUT/test
mkdir -p "$out"
build 49_test $here/test.cpp
build_san 49_test_san $here/test.cpp
tiny=(instances/small/*.in)
small=$(awk -F'\t' 'NR > 1 && $4 <= 200 && NR % 3 == 0 { print "instances/dev/" $1 }' instances/dev/manifest.tsv)
large=$(ls instances/plain/*n500*.in | grep -v -- -none-full- | awk 'NR % 2 == 0')
status=PASS
for args in "1500 $small samples/01.in samples/02.in ${tiny[*]:0:40}" "1500 $large"; do
    scratch/bin/49_test $args > "$out/walk.txt" 2>&1 || true
    tail -3 "$out/walk.txt"
    tail -1 "$out/walk.txt" | grep -qx PASS || status=FAIL
done
UBSAN_OPTIONS=halt_on_error=1 scratch/bin/49_test_san 300 "${TEST_FILES[@]}" > "$out/san.txt" 2>&1 || true
reports=$(grep -c -E 'ERROR|runtime error' "$out/san.txt" || true)
echo "sanitizer build: $(head -1 "$out/san.txt"), $reports reports"
[ "$reports" = 0 ] || status=FAIL

scratch/bin/49_test gate instances/{both,plain,judge_like,dev,holdout,mirror,mirror2,pins}/*.in > "$out/gates.txt"
wrong=$(awk '{ k = split($1, p, "/"); split(p[k], q, "_"); split(q[2], v, "-"); if (($2 == 1) != (v[2] != "none" && v[3] != "full")) print $1 }' "$out/gates.txt")
echo "gate against the name of the instance: $(wc -l < "$out/gates.txt") files, wrong: ${wrong:-none}"
[ -z "$wrong" ] || status=FAIL

build 49_fake_best solver/main.cpp -include tools/fake_clock.hpp
build 49_fake_soft $here/main.cpp -include tools/fake_clock.hpp
files=(instances/plain/*.in instances/pins/*n150*.in samples/*.in "${TEST_FILES[@]}" "${tiny[@]:0:20}")
printf '%s\n' "${files[@]}" | xargs -P 8 -n 1 sh -c 'n=$(echo "$0" | tr / _) a="0.004 300 12 1 1 1000 4 50 1" o='"$out"'
    scratch/bin/49_fake_best 0.004 < "$0" > "$o/$n.best"
    scratch/bin/49_fake_soft $a 0 < "$0" > "$o/$n.off"
    scratch/bin/49_fake_soft $a 1 < "$0" > "$o/$n.on"'
scratch/bin/49_test gate "${files[@]}" > "$out/fixed_gates.txt"
same_off=0 same_on=0 changed=0 valid=0
while read -r f gate; do
    n=$(echo "$f" | tr / _)
    if [ -s "$out/$n.best" ] && cmp -s "$out/$n.best" "$out/$n.off"; then same_off=$((same_off + 1)); else status=FAIL; echo "soft part off, the orders differ: $f"; fi
    if cmp -s "$out/$n.best" "$out/$n.on"; then same_on=$((same_on + 1)); elif [ "$gate" = 0 ]; then status=FAIL; echo "gate closed, the orders differ: $f"; else changed=$((changed + 1)); fi
    if scratch/bin/local_scorer "$f" "$out/$n.on" | grep -qx 'valid: yes'; then valid=$((valid + 1)); else status=FAIL; echo "not valid: $f"; fi
done < "$out/fixed_gates.txt"
echo "fixed work on ${#files[@]} instances: soft part off, the same order on $same_off; soft part on, the same order on $same_on, changed on $changed with the gate open; valid $valid"
echo $status
[ $status = PASS ]
