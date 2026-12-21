import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import evaluate
from mirror_bench import read, summary

WORK = ROOT / "scratch" / HERE.name


def verify():
    dev = ROOT / "instances/dev"
    files = [dev / row["file"] for row in read(dev / "manifest.tsv")
             if row["variant"] == "sparse-local-wide-mid" and int(row["N"]) >= 200]
    assert len(files) == 3
    with evaluate.lock():
        binaries = [WORK / "v74", WORK / "weak"]
        pairs = [(p, b) for p in files for b in binaries]
        results = evaluate.run_all([(b, [], p, WORK / f"{b.name}_{p.stem}.out") for p, b in pairs])
        assert all(r["valid"] == "yes" and r["clean"] for r in results)
        rows = [dict(file=f.name, family="dev", base=float(a["points"]), points=float(b["points"]),
                     seconds=b["seconds"]) for f, a, b in zip(files, results[::2], results[1::2])]
        summary(rows)
        ok, errors = evaluate.build(WORK / "weak.cpp", WORK / "san", evaluate.SANITIZED)
        if not ok:
            raise RuntimeError("\n".join(errors))
        files += sorted((ROOT / "instances/mirror3").glob("F1_*.in"))
        checks = evaluate.run_all([(WORK / "san", ["1"], p, WORK / f"san_{p.stem}.out") for p in files])
        assert all(r["valid"] == "yes" and r["clean"] for r in checks)
        print(len(checks), "sparse sanitizer checks passed")


if __name__ == "__main__":
    verify()
