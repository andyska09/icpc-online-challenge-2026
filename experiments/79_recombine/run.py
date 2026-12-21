import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from mirror_bench import bench, patched

WORK = ROOT / "scratch" / HERE.name
WORK.mkdir(parents=True, exist_ok=True)
fast = patched(WORK, HERE.parent / "78_swarm_screen/fast.diff").read_text()
finish = (HERE / "finish.hpp").read_text()
sources = {}
for name in ("cross", "beam", "both"):
    text = fast.replace("int main(", finish + "\nint main(")
    if name != "beam":
        text = text.replace("ord=two_stages(ord,bv);", "ord=cross_start(ord,bv,TIME_LIMIT);")
    if name != "cross":
        text = text.replace("ord=improve(std::move(ord),end);", "ord=polish(std::move(ord),end);")
    sources[name] = WORK / f"{name}.cpp"
    sources[name].write_text(text)
bench(WORK, sources, select=lambda r: int(r["seed"]) % 4 == 0)
