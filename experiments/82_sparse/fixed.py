import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import evaluate
from mirror_bench import patched, read

WORK = ROOT / "scratch" / HERE.name


def measure(pair):
    dataset, name = pair
    path = ROOT / "instances" / dataset / name
    outputs = []
    for binary in ("old_fixed", "new_fixed"):
        with path.open() as f:
            p = subprocess.run([WORK / binary, "0.004"], stdin=f, capture_output=True, check=True)
        assert p.stdout and p.stderr in (b"", b"active")
        outputs.append(p.stdout)
    if p.stderr:
        return name
    assert outputs[0] == outputs[1], name
    return None


def fixed():
    WORK.mkdir(parents=True, exist_ok=True)
    old = WORK / "old.cpp"
    old.write_bytes(subprocess.check_output(["git", "show", "2270616:solver/main.cpp"]))
    new = WORK / "new.cpp"
    source = patched(WORK, HERE / "weak.diff").read_text()
    anchor = "  ord=two_stages(ord,bv);"
    assert source.count(anchor) == 1
    new.write_text(source.replace(anchor, '  if(sparse_gain)fputs("active",stderr);\n' + anchor))
    with evaluate.lock():
        for path, name in [(old, "old_fixed"), (new, "new_fixed")]:
            ok, issues = evaluate.build(path, WORK / name, [*evaluate.RELEASE, "-include", ROOT / "tools/fake_clock.hpp"])
            if not ok or issues:
                raise RuntimeError("\n".join(issues))
        with ThreadPoolExecutor(8) as pool:
            for dataset in ("mirror3", "mirror2", "mirror", "dev"):
                files = read(ROOT / "instances" / dataset / "manifest.tsv")
                active = list(filter(None, pool.map(measure, [(dataset, row["file"]) for row in files])))
                print(dataset, len(files)-len(active), "identical, active", active, flush=True)


if __name__ == "__main__":
    fixed()
