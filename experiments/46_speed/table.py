"""Print the table of experiment 46 from the results in OUT_DIR: the share of time by part, the moves per second and the points, by kind.

uv run experiments/46_speed/table.py OUT_DIR

A profile file holds one sample a line: the program counter, the link register and the return addresses of the frames.
A part of the time is the function that anneal calls at the sample.
"""
import csv
import math
import re
import subprocess
import sys
import tempfile
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
OWN = ["best_move_at", "chain_move", "apply_block", "places_best", "pair_move", "build_lists", "build_penalty", "anneal"]
PARTS = {"chain moves": {"best_move_at", "chain_move", "apply_block"}, "pair windows": {"pair_move", "places_best"},
         "list builds": {"build_lists"}}


def own_names(lines):
    names = []
    for line in lines:
        head = line.split(" (in ")[0]
        names += [name for name in OWN if re.search(r"(^|[\s:*&])" + name + r"\(", head)]
    return names


def profile(binary, folder):
    samples = []
    for path in sorted(folder.glob("*.prof")):
        kind = path.stem.split("_")[1]
        for line in path.read_text().splitlines():
            frames = [int(x[1:], 16) - (0 if d == 0 else 4) for d, x in enumerate(line.split()) if x.startswith("m")]
            samples.append((kind, frames))
    addresses = sorted({a for _, frames in samples for a in frames})
    with tempfile.NamedTemporaryFile("w", suffix=".txt") as f:
        f.write("\n".join(hex(a) for a in addresses))
        f.flush()
        out = subprocess.run(["atos", "-o", binary, "-arch", "arm64", "-i", "-f", f.name], capture_output=True, text=True,
                             check=True).stdout
    chains = dict(zip(addresses, [g.strip().splitlines() for g in out.strip().split("\n\n")]))
    shares = defaultdict(Counter)
    for kind, frames in samples:
        names = [name for a in frames for name in own_names(chains.get(a, []))]
        below = set(names[:names.index("anneal")]) if "anneal" in names else {"build_penalty"}
        part = next((p for p, members in PARTS.items() if members & below), "other moves")
        shares[kind]["setup" if "build_penalty" in below else part] += 1
    return {kind: {p: 100 * c / sum(count.values()) for p, c in count.items()} for kind, count in shares.items()}


def moves(path):
    out = defaultdict(dict)
    for line in path.read_text().splitlines():
        version, name, iterations, _, seconds = line.split()
        out[version][name] = int(iterations) / float(seconds)
    return out["base"], out["fast"]


def points(path):
    with open(path) as f:
        return {row["file"]: float(row["points"]) for row in csv.DictReader(f, delimiter="\t")}


def spread(values):
    mean = sum(values) / len(values)
    return f"{mean:+.3f} ± {math.sqrt(sum((v - mean) ** 2 for v in values) / (len(values) - 1) / len(values)):.3f}"


def ratio(base, new, names):
    return math.exp(sum(math.log(new[x] / base[x]) for x in names) / len(names))


def main():
    if len(sys.argv) != 2 or sys.argv[1] == "--help":
        sys.exit(__doc__)
    out = Path(sys.argv[1])
    dwarf = ROOT / "scratch/bin/46_prof_base.dSYM/Contents/Resources/DWARF/46_prof_base"
    shares = profile(dwarf, out / "base_profile")
    base_moves, fast_moves = moves(out / "moves.txt")
    base, fast, long = (points(out / f"{name}_plain.tsv") for name in ("base", "fast", "base_long"))
    print("| kind | chain moves in % of time | pair windows in % | list builds in % | other moves in % | base: million moves per second "
          "at N = 500 | fast against base: moves per second at N = 300 | at N = 500 | fast against base: points at 4.3 s | "
          "base at 8.6 s against 4.3 s: points |")
    print("|:--|--:|--:|--:|--:|--:|--:|--:|--:|--:|")
    kinds = sorted(shares)
    for kind in kinds:
        share = shares[kind]
        at = {size: [x for x in base_moves if f"_{kind}_n{size}_" in x] for size in (300, 500)}
        files = [f for f in base if f"_{kind}_" in f]
        print(f"| {kind} | " + " | ".join(f"{share.get(p, 0):.0f}" for p in [*PARTS, "other moves"]) +
              f" | {sum(base_moves[x] for x in at[500]) / len(at[500]) / 1e6:.1f}"
              f" | {ratio(base_moves, fast_moves, at[300]):.2f} | {ratio(base_moves, fast_moves, at[500]):.2f}"
              f" | {sum(fast[f] - base[f] for f in files) / len(files):+.3f} | {sum(long[f] - base[f] for f in files) / len(files):+.3f} |")
    for name in ("plain", "judge_like"):
        b, f, g = (points(out / f"{v}_{name}.tsv") for v in ("base", "fast", "base_long"))
        speed = ""
        if name == "plain":
            mean_share = {p: sum(shares[k].get(p, 0) for k in kinds) / len(kinds) for p in [*PARTS, "other moves"]}
            large = [x for x in base_moves if "_n500_" in x]
            speed = " | ".join(f"{mean_share[p]:.0f}" for p in mean_share) + \
                f" | {sum(base_moves[x] for x in large) / len(large) / 1e6:.1f}" + \
                f" | {ratio(base_moves, fast_moves, [x for x in base_moves if '_n300_' in x]):.2f}" + \
                f" | {ratio(base_moves, fast_moves, large):.2f}"
        else:
            speed = " | ".join(["–"] * 7)
        print(f"| all `{name}`, {len(b)} instances | {speed} | {spread([f[x] - b[x] for x in b])} | {spread([g[x] - b[x] for x in b])} |")


main()
