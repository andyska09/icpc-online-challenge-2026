import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import evaluate

WORK = ROOT / "scratch" / HERE.name


def check():
    source = WORK / "exchange8.cpp"
    binary = WORK / "check"
    flags = [*evaluate.RELEASE, "-DPACKED_SOLVER", "-DCHECK_EXCHANGE", f'-DSOLVER="{source}"']
    with evaluate.lock():
        ok, errors = evaluate.build(ROOT / "tools/check_moves.cpp", binary, flags)
        if not ok or errors:
            raise RuntimeError("\n".join(errors))
        files = sorted((ROOT / "instances/mirror3").glob("*.in"))[::4]
        files += sorted((ROOT / "instances/dev").glob("*.in"))[::5]
        subprocess.run([binary, "exchange", *files], check=True)


if __name__ == "__main__":
    check()
