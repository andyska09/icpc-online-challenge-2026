"""Order the agents of each instance of a set with LKH-3, as a sequential ordering problem (SOP) on the arcs.

uv run experiments/39_sop_baseline/lkh.py LKH SET_DIR GAIN_TSV OUT_DIR OUT_TSV

The weight of the arc i -> j is S / (Q + G0) - 0.002 R. G0 is the gain of the instance in GAIN_TSV, a result of
tools/evaluate.py. Node 1 is a start before all agents and node N + 2 an end after all agents. If the gain of the
LKH-3 order differs from G0 by more than 1 %, a second run uses that gain as G0. OUT_TSV gets one row for each run,
scored by the organizers' scorer. 8 runs go at once.
"""
import csv
import re
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
SCORER = ROOT / "scratch/bin/local_scorer"
SPAN = 10**6
INFINITE = 10 * SPAN
PARAMETERS = "SPECIAL\nPROBLEM_FILE = {stem}.sop\nTOUR_FILE = {stem}.tour\nRUNS = 1\nMAX_TRIALS = 1000000000\nTIME_LIMIT = 60\n"


def read(instance):
    tokens = Path(instance).read_text().split()
    n = int(tokens[0])
    q = sum(float(tokens[3 + 4 * i]) for i in range(n))
    at = 3 + 4 * n
    s = [list(map(float, tokens[at + i * n : at + (i + 1) * n])) for i in range(n)]
    at += n * n
    r = [list(map(float, tokens[at + i * n : at + (i + 1) * n])) for i in range(n)]
    at += n * n
    edges = [(int(tokens[at + 1 + 2 * k]), int(tokens[at + 2 + 2 * k])) for k in range(int(tokens[at]))]
    return n, q, s, r, edges


def write_problem(instance, g0, stem):
    n, q, s, r, edges = read(instance)
    w = {(i, j): s[i][j] / (q + g0) - 0.002 * r[i][j] for i in range(n) for j in range(n) if i != j}
    scale = SPAN / (max(w.values()) - min(w.values()))
    weight = {arc: round(scale * value) for arc, value in w.items()}
    top = max(weight.values())
    size = n + 2
    c = [[0] * size for _ in range(size)]
    c[0][size - 1] = INFINITE
    for i in range(1, size):
        c[i][0] = -1
    for j in range(1, size - 1):
        c[size - 1][j] = -1
    for (i, j), value in weight.items():
        c[i + 1][j + 1] = top - value
    for u, v in edges:
        c[v][u] = -1
    head = f"NAME: {Path(stem).name}\nTYPE: SOP\nDIMENSION: {size}\nEDGE_WEIGHT_TYPE: EXPLICIT\n"
    head += f"EDGE_WEIGHT_FORMAT: FULL_MATRIX\nEDGE_WEIGHT_SECTION\n{size}\n"
    Path(f"{stem}.sop").write_text(head + "\n".join(" ".join(map(str, row)) for row in c) + "\nEOF\n")
    Path(f"{stem}.par").write_text(PARAMETERS.format(stem=stem))
    return n, scale


def write_order(stem, n):
    tour_file = Path(f"{stem}.tour")
    if not tour_file.exists():
        return False
    tokens = tour_file.read_text().split("TOUR_SECTION")[1].split()
    tour = list(map(int, tokens[: tokens.index("-1")]))
    if tour[0] != 1 or tour[-1] != n + 2 or sorted(tour) != list(range(1, n + 3)):
        sys.exit(f"{stem}.tour is not a path from node 1 to node {n + 2}")
    Path(f"{stem}.out").write_text(" ".join(str(node - 1) for node in tour[1:-1]) + "\n")
    return True


def run(lkh, instance, out_dir, step, g0):
    stem = out_dir / f"{instance.stem}.{step}"
    Path(f"{stem}.tour").unlink(missing_ok=True)
    n, scale = write_problem(instance, g0, stem)
    start = time.perf_counter()
    done = subprocess.run([lkh, f"{stem}.par"], capture_output=True, text=True)
    seconds = time.perf_counter() - start
    Path(f"{stem}.log").write_text(done.stdout + done.stderr)
    found = re.findall(r"Cost = (\d+)_(\d+)", done.stdout)
    report = {"valid": "no", "points": "0", "gain": "0", "risk": "0"}
    if write_order(stem, n):
        text = subprocess.run([SCORER, instance, f"{stem}.out"], capture_output=True, text=True).stdout
        report = dict(line.split(": ", 1) for line in text.splitlines() if ": " in line)
    return {
        "file": instance.name,
        "step": step,
        "g0": f"{g0:.6f}",
        "scale": f"{scale:.6g}",
        "valid": report["valid"],
        "points": report["points"],
        "gain": report["gain"],
        "risk": report["risk"],
        "penalty": found[-1][0] if found else "none",
        "seconds": f"{seconds:.3f}",
    }


def main():
    if len(sys.argv) != 6:
        sys.exit(__doc__)
    lkh, set_dir, gain_tsv, out_dir, out_tsv = sys.argv[1], Path(sys.argv[2]), sys.argv[3], Path(sys.argv[4]), sys.argv[5]
    out_dir.mkdir(parents=True, exist_ok=True)
    with open(gain_tsv) as f:
        gains = {row["file"]: float(row["gain"]) for row in csv.DictReader(f, delimiter="\t")}
    with open(set_dir / "manifest.tsv") as f:
        files = [row["file"] for row in csv.DictReader(f, delimiter="\t")]
    with ThreadPoolExecutor(8) as pool:
        first = list(pool.map(lambda file: run(lkh, set_dir / file, out_dir, 1, gains[file]), files))
        again = [
            row
            for row in first
            if row["valid"] == "yes" and abs(float(row["gain"]) - gains[row["file"]]) > 0.01 * gains[row["file"]]
        ]
        second = list(pool.map(lambda row: run(lkh, set_dir / row["file"], out_dir, 2, float(row["gain"])), again))
    with open(out_tsv, "w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=list(first[0]), delimiter="\t")
        writer.writeheader()
        writer.writerows(first + second)
    print(f"runs {len(first) + len(second)}, second runs {len(second)}, invalid {sum(r['valid'] != 'yes' for r in first + second)}")


main()
