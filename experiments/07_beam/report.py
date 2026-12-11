import csv
import math
from collections import defaultdict
from pathlib import Path

RUNS = Path(__file__).resolve().parent.parent / "runs/screen"
BASE = "07_base"
FAMILIES = ["gain", "cost", "risk", "mixed", "all"]
PARTS = ["shape", "precedence", "intervals", "budget"]


def read(name):
    with open(RUNS / f"{name}.tsv") as f:
        return {row["file"]: float(row["points"]) for row in csv.DictReader(f, delimiter="\t")}


def mean_error(values):
    mean = sum(values) / len(values)
    error = math.sqrt(sum((v - mean) ** 2 for v in values) / max(len(values) - 1, 1) / len(values))
    return mean, error


def groups(name):
    family, variant = name.split("_")[:2]
    out = {"family": family, "all": "all"}
    out.update(zip(PARTS, variant.split("-")))
    return out


def main():
    names = sorted(p.stem for p in RUNS.glob("07_*.tsv"))
    names.remove(BASE)
    names.insert(0, BASE)
    base = read(BASE)
    runs = {name: read(name) for name in names}
    print("| variant | " + " | ".join(FAMILIES) + " | difference |")
    print("|:--|" + "--:|" * (len(FAMILIES) + 1))
    for name in names:
        by = defaultdict(list)
        for file, points in runs[name].items():
            by[groups(file)["family"]].append(points)
            by["all"].append(points)
        diff = [runs[name][f] - base[f] for f in base if f in runs[name]]
        mean, error = mean_error(diff)
        cells = [f"{sum(by[f]) / len(by[f]):.2f}" for f in FAMILIES]
        print(f"| {name} | " + " | ".join(cells) + f" | {mean:+.2f} ± {error:.2f} |")
    for part in PARTS:
        print(f"\nmean difference to {BASE} by {part}")
        values = sorted({groups(f)[part] for f in base})
        print("variant\t" + "\t".join(f"{v}" for v in values))
        for name in names[1:]:
            cells = []
            for v in values:
                diff = [runs[name][f] - base[f] for f in base if groups(f)[part] == v and f in runs[name]]
                mean, error = mean_error(diff)
                cells.append(f"{mean:+.2f}±{error:.2f}({len(diff)})")
            print(name + "\t" + "\t".join(cells))


main()
