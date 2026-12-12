#!/usr/bin/env bash
set -u
solver=$1 results=$2 cls=$3 seed=$4
d=$(cd "$(dirname "$0")" && pwd)
bin=$d/../../scratch/bin
base=$d/work/$(basename "$solver").$cls.$seed
mkdir -p "$d/work" "$d/fail"

info=$("$bin/02_gen" "$cls" "$seed" 2>&1 >"$base.in")
TIMEFORMAT=%3R
secs=$( { time "$solver" <"$base.in" >"$base.out" 2>"$base.err"; } 2>&1 )
rc=$?
valid=$("$bin/local_scorer" "$base.in" "$base.out" | sed -n 's/^valid: //p')
err_bytes=$(wc -c <"$base.err" | tr -d ' ')
echo "$cls $seed $rc $secs ${valid:-none} $err_bytes $info" >>"$results"
if [ "$valid" != yes ] || [ "$rc" != 0 ] || [ "$err_bytes" != 0 ]; then
    mv "$base.in" "$base.out" "$base.err" "$d/fail/"
else
    rm -f "$base.in" "$base.out" "$base.err"
fi
