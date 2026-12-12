#!/usr/bin/env bash
set -u
name=$1 cls=$2 seed=$3
bin=scratch/bin out=scratch/$name
base=$out/work/$cls.$seed
info=$("$bin/gen_legal" "$cls" "$seed" 2>&1 >"$base.in")
verdict() { "$bin/local_scorer" "$base.in" "$base.out" | sed -n 's/^valid: //p'; }
"$bin/$name" 0.5 <"$base.in" >"$base.out" 2>/dev/null
short=$(verdict)
full=$short
if [ "$short" != yes ]; then
    "$bin/$name" <"$base.in" >"$base.out" 2>/dev/null
    full=$(verdict)
    cp "$base.in" "$out/fail/"
fi
echo "$cls $seed ${short:-none} ${full:-none} $info" >>"$out/results.txt"
rm -f "$base.in" "$base.out"
