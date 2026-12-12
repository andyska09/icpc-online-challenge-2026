"""For each kind and size: the points of our solver at 4.3 s and at 30 s and of LKH-3, and LKH-3 against ours at 30 s.

uv run experiments/39_sop_baseline/table.py MANIFEST OURS_TSV OURS_LONG_TSV LKH_TSV

LKH_TSV has one row for each run of LKH-3, and the table keeps the run with the most points for each instance.
After the table it prints the facts of each instance.
"""
import csv
import statistics
import sys


def read(path):
    with open(path) as f:
        return list(csv.DictReader(f, delimiter="\t"))


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    manifest = read(sys.argv[1])
    short = {row["file"]: row for row in read(sys.argv[2])}
    long = {row["file"]: row for row in read(sys.argv[3])}
    lkh_runs = read(sys.argv[4])
    lkh = {}
    for row in lkh_runs:
        if row["file"] not in lkh or float(row["points"]) > float(lkh[row["file"]]["points"]):
            lkh[row["file"]] = row
    runs = (short, long, lkh)

    def change(file):
        return 100 * (float(lkh[file]["points"]) - float(long[file]["points"])) / float(long[file]["points"])

    def means(files):
        return " | ".join(f"{statistics.mean(float(run[file]['points']) for file in files):.4f}" for run in runs)

    print("| kind | N | ours 4.3 s | ours 30 s | LKH-3 | LKH-3 minus ours 30 s in % |")
    print("|:--|--:|--:|--:|--:|--:|")
    for variant, n in sorted({(row["variant"], int(row["N"])) for row in manifest}):
        files = [row["file"] for row in manifest if row["variant"] == variant and int(row["N"]) == n]
        print(f"| {variant} | {n} | {means(files)} | {statistics.mean(map(change, files)):+.2f} |")
    files = [row["file"] for row in manifest]
    spread = statistics.stdev(map(change, files)) / len(files) ** 0.5
    print(f"| all, {len(files)} instances | | {means(files)} | {statistics.mean(map(change, files)):+.2f} ± {spread:.2f} |")

    print("\nfile\tours 4.3 s: points gain risk\tours 30 s: points gain risk\tLKH-3: points gain risk\t"
          "LKH-3 run: step of runs, g0, scale, penalty, seconds")
    for file in files:
        facts = ["\t".join((run[file]["points"], run[file]["gain"], run[file]["risk"])) for run in runs]
        steps = sum(row["file"] == file for row in lkh_runs)
        best = lkh[file]
        print(f"{file}\t" + "\t".join(facts) + f"\t{best['step']} of {steps}\t{best['g0']}\t{best['scale']}"
              f"\t{best['penalty']}\t{best['seconds']}")
    for row in lkh_runs:
        print("run\t" + "\t".join(row.values()))


main()
