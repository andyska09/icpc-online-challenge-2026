import csv
import math
import statistics
import subprocess
from collections import defaultdict
from pathlib import Path

import evaluate

ROOT = evaluate.ROOT


def read(path):
    with path.open() as f:
        return list(csv.DictReader(f, delimiter="\t"))


def baseline(name):
    if name == "mirror3":
        rows = read(ROOT / "experiments/77_mirror3/v74_4.3.tsv")
    else:
        rows = [r for r in read(ROOT / "experiments/75_mirror_check/results.tsv")
                if r["set"] == name and r["solver"] == "v74" and r["seed"] == "0"]
    assert len(rows) == 100 and all(r["valid"] == "yes" for r in rows)
    return {r["file"]: float(r["points"]) for r in rows}


def patched(work, patch):
    source = work / (patch.stem + ".cpp")
    original = subprocess.check_output(["git", "show", "2270616:solver/main.cpp"])
    source.write_bytes(original)
    subprocess.run(["patch", "-s", source], input=patch.read_bytes(), check=True)
    return source


def fmt(values):
    se = statistics.stdev(values) / math.sqrt(len(values)) if len(values) > 1 else 0
    return f"{statistics.mean(values):+.4f} ± {se:.4f}"


def summary(rows):
    for family in ["all", *sorted({r["family"] for r in rows})]:
        group = [r for r in rows if family == "all" or r["family"] == family]
        diff = [r["points"] - r["base"] for r in group]
        pct = [100 * d / r["base"] for d, r in zip(diff, group)]
        print(f'{family:10s} {sum(x > 0 for x in diff)}/{len(group)}  {fmt(diff)} pts  {fmt(pct)} %  '
              f'total {100 * sum(diff) / sum(r["base"] for r in group):+.4f}%  '
              f'max {max(r["seconds"] for r in group):.3f}s', flush=True)


def bench(work, sources, name="mirror3", select=lambda r: True, tag="screen"):
    work = Path(work)
    work.mkdir(parents=True, exist_ok=True)
    folder = ROOT / "instances" / name
    rows = [r for r in read(folder / "manifest.tsv") if select(r)]
    base = baseline(name)
    assert rows and all(r["file"] in base for r in rows)
    with evaluate.lock():
        evaluate.BIN.mkdir(exist_ok=True, parents=True)
        for label, src in [("local_scorer", ROOT / "local_scorer.cpp"), *sources.items()]:
            if src.suffix == ".diff":
                src = patched(work, src)
            binary = (evaluate.BIN if label == "local_scorer" else work) / label
            ok, issues = evaluate.build(src, binary)
            if not ok or issues:
                raise RuntimeError("\n".join(issues))
        labels = list(sources)
        pairs = [(r, labels[(i + j) % len(labels)]) for i, r in enumerate(rows) for j in range(len(labels))]
        jobs = [(work / k, ["4.3"], folder / r["file"], work / f'{k}_{r["file"]}.out') for r, k in pairs]
        results = evaluate.run_all(jobs)
    grouped = defaultdict(list)
    for (r, k), result in zip(pairs, results):
        if result["valid"] != "yes" or not result["clean"]:
            raise RuntimeError((r["file"], k, result))
        grouped[k].append(dict(solver=k, file=r["file"], family=r["family"], base=base[r["file"]],
                               points=float(result["points"]), seconds=result["seconds"]))
    if "base" in grouped:
        reference = {r["file"]: r["points"] for r in grouped["base"]}
        for k, data in grouped.items():
            if k != "base":
                for r in data:
                    r["base"] = reference[r["file"]]
    with (work / f"{name}_{tag}.tsv").open("w") as f:
        writer = csv.DictWriter(f, fieldnames=grouped[labels[0]][0], delimiter="\t", lineterminator="\n")
        writer.writeheader()
        for k, data in grouped.items():
            writer.writerows(data)
            print(name, tag, k, "vs", "fresh v74" if "base" in grouped and k != "base" else "saved v74")
            summary(data)
    return grouped
