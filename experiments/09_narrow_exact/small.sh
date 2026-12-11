#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
equal=0 lower=0 wrong=0 proven=0 total=0
for f in scratch/instances/small/*.in; do
    read -r _ _ points bound _ _ < <(scratch/bin/09_exact "$f" 2>/dev/null)
    best=$(sed -n 's/.*best_points: \([0-9.e+-]*\).*/\1/p' "${f%.in}.brute")
    read -r e l w p < <(awk -v a="$points" -v b="$best" -v u="$bound" 'BEGIN { t = 1e-9 * (b > 1 ? b : 1) + 1e-10;
        print (a >= b - t && a <= b + t), (a < b - t), (u < b - t || a > b + t), (u - a <= 1e-7 * (a > 1 ? a : 1)) }')
    equal=$((equal + e)) lower=$((lower + l)) wrong=$((wrong + w)) proven=$((proven + p)) total=$((total + 1))
    [ "$w" = 1 ] && echo "WRONG $f: points $points bound $bound best $best"
    [ "$l" = 1 ] && echo "lower $f: points $points bound $bound best $best"
done
echo "instances $total, equal $equal, lower $lower, wrong $wrong, bound equal to points $proven"
