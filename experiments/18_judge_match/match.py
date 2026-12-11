"""Put the gain between two solvers on the judge's tests next to the same gain on our instances.

uv run experiments/18_judge_match/match.py JUDGE_OLD JUDGE_NEW OLD_TSV NEW_TSV
"""
import csv
import re
import sys
from collections import defaultdict

ROW = re.compile(r"#(\d+): OK \[\d+ms, (\d+)MB\]: points ([\d.]+)")
LARGE = 1.5


def judge(path):
    with open(path) as f:
        return {int(m[1]): (int(m[2]), float(m[3])) for m in ROW.finditer(f.read())}


def results(path):
    with open(path) as f:
        return {row["file"]: row for row in csv.DictReader(f, delimiter="\t")}


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    groups = defaultdict(list)
    old, new = judge(sys.argv[1]), judge(sys.argv[2])
    for test, (memory, points) in old.items():
        groups[f"judge, {memory} MB"].append((points, new[test][1]))
    old, new = results(sys.argv[3]), results(sys.argv[4])
    for name, row in sorted(old.items(), key=lambda item: int(item[1]["n"])):
        groups[f"ours, N = {row['n']}"].append((float(row["points"]), float(new[name]["points"])))
    print(f"| tests | count | mean points | mean gain | mean gain in % | tests that gain above {LARGE} % | their mean points |")
    print("|:--|--:|--:|--:|--:|--:|--:|")
    for group, pairs in groups.items():
        gains = [b - a for a, b in pairs]
        shares = [100 * (b - a) / a for a, b in pairs]
        large = [b for a, b in pairs if 100 * (b - a) / a > LARGE]
        print(
            f"| {group} | {len(pairs)} | {sum(b for _, b in pairs) / len(pairs):.2f} | {sum(gains) / len(gains):+.3f} "
            f"| {sum(shares) / len(shares):+.2f} | {len(large)} | {f'{sum(large) / len(large):.2f}' if large else ''} |"
        )


main()
