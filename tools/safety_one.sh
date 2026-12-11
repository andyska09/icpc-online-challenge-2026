#!/usr/bin/env bash
set -u
cls=$1 seed=$2
bin=scratch/bin out=scratch/22_safety
base=$out/work/$cls.$seed
info=$("$bin/gen_legal" "$cls" "$seed" 2>&1 >"$base.in")
verdict() { "$bin/local_scorer" "$base.in" "$base.out" | sed -n 's/^valid: //p'; }
"$bin/22_solver" 0.5 <"$base.in" >"$base.out" 2>/dev/null
short=$(verdict)
full=$short
if [ "$short" != yes ]; then
    "$bin/22_solver" <"$base.in" >"$base.out" 2>/dev/null
    full=$(verdict)
    cp "$base.in" "$out/fail/"
fi
echo "$cls $seed ${short:-none} ${full:-none} $info" >>"$out/results.txt"
rm -f "$base.in" "$base.out"
