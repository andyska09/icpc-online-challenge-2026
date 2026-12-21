import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from mirror_bench import bench, patched

WORK = ROOT / "scratch" / HERE.name
WORK.mkdir(parents=True, exist_ok=True)
weak = patched(WORK, HERE.parent / "82_sparse/weak.diff").read_text()
start = weak.index("  if(n>=200&&drag_on&&!all_full)")
end = weak.index("  vi gr=", start)
active = weak[:start] + "  sparse_gain=true;\n" + weak[end:]
sources = {"base": WORK / "base.cpp"}
sources["base"].write_bytes(subprocess.check_output(["git", "show", "2270616:solver/main.cpp"]))
for name, text in {
    "both": active,
    "cuts": active.replace(" if(sparse_gain){", " if(false){"),
    "lists": active.replace("if(sparse_gain)for", "if(false)for").replace("sparse_gain&&", "false&&"),
}.items():
    sources[name] = WORK / f"{name}.cpp"
    sources[name].write_text(text)


def compare(tag, variants, first):
    bench(WORK, variants, select=lambda r: r["family"] != "F1" and (int(r["seed"]) % 4 == 0) == first, tag=tag)


compare("screen", sources, True)
compare("fresh", {k: sources[k] for k in ("base", "both", "cuts")}, False)
