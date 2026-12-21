# /// script
# requires-python = ">=3.11"
# ///
"""Decode a judge protocol from experiments/76_probes/probe3.cpp.

uv run experiments/76_probes/decode3.py PROTOCOL_FILE [BASE_MB] [PROBE1_FILE] [PROBE2_FILE] [V74_FILE]
"""
import re
import sys
from pathlib import Path

ROW = re.compile(r"#(\d+): OK \[(\d+)ms, (\d+)MB\]: points ([\d.]+)")
X_NAMES = ["<0.20", "<0.35", "<0.50", "<0.65", "<0.78", "<0.88", "<0.95", "<0.995", ">=0.995"]
Y_NAMES = ["S<10", "S<25", "S<42", "Smid_Q<25", "Smid_Q>=25", "S>58"]


def parse(path):
    return {int(m[1]): (int(m[2]), int(m[3]), float(m[4])) for m in ROW.finditer(Path(path).read_text())}


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    here = Path(__file__).resolve().parent
    p3 = parse(sys.argv[1])
    base_mb = float(sys.argv[2]) if len(sys.argv) > 2 else 9.0
    p1 = parse(sys.argv[3] if len(sys.argv) > 3 else here / "probe1_judge.txt") if (Path(sys.argv[3]) if len(sys.argv) > 3 else here / "probe1_judge.txt").exists() else {}
    p2 = parse(sys.argv[4] if len(sys.argv) > 4 else here / "probe2_judge.txt") if (Path(sys.argv[4]) if len(sys.argv) > 4 else here / "probe2_judge.txt").exists() else {}
    v74_p = Path(sys.argv[5]) if len(sys.argv) > 5 else here.parent / "18_judge_match/judge_74.txt"
    v74 = parse(v74_p) if v74_p.exists() else {}
    print(f"using base_mb={base_mb:.1f} (probe3 alloc = 12 + 4*mc, UB = 25 + 1.5*mc, cpu = 900 + 60*tc)")
    print("test  N    C/B      meanS_Q     mem  mc moff  UB_est   smith  greedy   sa025     v74  74/025%    gap  gap%")
    for t in sorted(p3):
        ms, mem, s025 = p3[t]
        tc = max(0, min(53, round((ms - 915.0) / 60.0)))
        x, y = divmod(tc, 6)
        if t in p1:
            code1 = max(0, min(35, round((p1[t][1] - 7.5) / 6.0)))
            off1 = p1[t][1] - (10 + 6 * code1)
            eff_base = 12.0 + off1
        else:
            eff_base = base_mb
        mc = max(0, min(50, round((mem - eff_base) / 4.0)))
        moff = mem - (12 + 4 * mc)
        mflag = "?" if abs((mem - eff_base) - 4.0 * mc) >= 1.7 else " "
        ub = 25.0 + 1.5 * mc
        n_est = round((p1[t][0] - 200.0) / 8.0) if t in p1 else -1
        sm = p2[t][2] if t in p2 else float("nan")
        gr = p1[t][2] if t in p1 else float("nan")
        vp = v74[t][2] if t in v74 else float("nan")
        d025 = f"{100.0 * (vp - s025) / s025:+7.2f}%" if (t in v74 and s025 > 0) else "    n/a"
        gap = ub - vp if t in v74 else float("nan")
        gpct = f"{100.0 * gap / vp:5.1f}%" if (t in v74 and vp > 0) else "   n/a"
        print(f"{t:4d} {n_est:3d}  {X_NAMES[x]:7s}  {Y_NAMES[y]:10s}  {mem:3d}  {mc:2d}{mflag} {moff:+3d}  {ub:6.1f}  {sm:6.2f}  {gr:6.2f}  {s025:6.2f}  {vp:6.2f}  {d025:>8s}  {gap:5.1f}  {gpct:>5s}")


if __name__ == "__main__":
    main()
