"""Run the exact program of 09_narrow_exact on instances, stop it at a time or memory cap, and score its order.

uv run experiments/42_width_sweep/exact.py EXACT_BINARY OUT_DIR RESULT_TSV SECONDS GIGABYTES INSTANCE...

Writes one row for each instance. proven is yes when the upper bound is at most 1e-7 above the points of the order.
"""
import csv
import subprocess
import sys
import time
from pathlib import Path

SCORER = Path(__file__).resolve().parent.parent.parent / "scratch/bin/local_scorer"


def rss_gb(pid):
    out = subprocess.run(["ps", "-o", "rss=", "-p", str(pid)], capture_output=True, text=True).stdout.strip()
    return int(out) / 2**20 if out else 0.0


def run(binary, instance, output, seconds, gigabytes):
    output.unlink(missing_ok=True)
    start, peak, status = time.perf_counter(), 0.0, "done"
    child = subprocess.Popen([binary, instance, output], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
    while child.poll() is None:
        peak = max(peak, rss_gb(child.pid))
        if peak > gigabytes or time.perf_counter() - start > seconds:
            status = "memory cap" if peak > gigabytes else "time cap"
            child.kill()
        time.sleep(0.2)
    words = child.stdout.read().split()
    row = {"file": Path(instance).name, "status": status, "widest": words[1] if len(words) > 1 else "",
           "points": "", "exact_points": "", "bound": "", "proven": "no", "mu": "", "cost_over_budget": "",
           "seconds": f"{time.perf_counter() - start:.1f}", "peak_gb": f"{peak:.2f}"}
    if status == "done" and len(words) == 6:
        report = subprocess.run([SCORER, instance, output], capture_output=True, text=True).stdout
        fields = dict(line.split(": ", 1) for line in report.splitlines() if ": " in line)
        points, bound = float(words[2]), float(words[3])
        row.update(points=fields.get("points", "") if fields.get("valid") == "yes" else "invalid",
                   exact_points=words[2], bound=words[3], mu=words[4], cost_over_budget=words[5],
                   proven="yes" if bound - points <= 1e-7 * max(points, 1.0) else "no")
    elif status == "done":
        row["status"] = " ".join(words[2:])
    return row


def main():
    if len(sys.argv) < 7:
        sys.exit(__doc__)
    binary, out_dir, result = sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3])
    seconds, gigabytes = float(sys.argv[4]), float(sys.argv[5])
    out_dir.mkdir(parents=True, exist_ok=True)
    rows = []
    for instance in sys.argv[6:]:
        rows.append(run(binary, instance, out_dir / (Path(instance).stem + ".out"), seconds, gigabytes))
        print("\t".join(rows[-1].values()), flush=True)
    with open(result, "w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0]), delimiter="\t")
        writer.writeheader()
        writer.writerows(rows)


main()
