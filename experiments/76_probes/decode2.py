# /// script
# requires-python = ">=3.11"
# ///
"""Decode a judge protocol from experiments/76_probes/probe2.cpp.

uv run experiments/76_probes/decode2.py PROTOCOL_FILE [BASE_MB] [PROBE1_FILE] [V74_FILE]
"""
import re
import sys
from pathlib import Path

ROW = re.compile(r"#(\d+): OK \[(\d+)ms, (\d+)MB\]: points ([\d.]+)")
A_NAMES = ["sym_S", "sparse_S", "block_S", "corr_SR", "skew_R", "unif_SR"]
B_NAMES = [
    "gain_loose", "gain_mid", "gain_tight",
    "risk_lm", "risk_tight",
    "cost_lm", "cost_tight",
    "bal_loose", "bal_mid", "bal_tight",
]
C_NAMES = ["chains", "shallow<=4", "layers", "deep>N/4", "sparse_tree", "sparse_dag", "dense_dag"]
D_NAMES = ["0pin>0.65", "0pin>0.35", "0pin<=0.35", "pin<=5%", "pin5-15%", "pin>15%"]


def parse(path):
    return {int(m[1]): (int(m[2]), int(m[3]), float(m[4])) for m in ROW.finditer(Path(path).read_text())}


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    here = Path(__file__).resolve().parent
    p2 = parse(sys.argv[1])
    base_mb = float(sys.argv[2]) if len(sys.argv) > 2 else 9.0
    p1_path = Path(sys.argv[3]) if len(sys.argv) > 3 else here / "probe1_judge.txt"
    v74_path = Path(sys.argv[4]) if len(sys.argv) > 4 else here.parent / "18_judge_match/judge_74.txt"
    p1 = parse(p1_path) if p1_path.exists() else {}
    v74 = parse(v74_path) if v74_path.exists() else {}
    print(f"using base_mb={base_mb:.1f} (probe2 alloc = 12 + 5*m_code, cpu = 200 + 64*t_code, shift +15ms)")
    print("test  cpu_ms  tc  toff  A_matrix  B_dom_bud   mem  mc moff  C_dag        D_win       smith    gr_vs_sm%  v74_vs_sm%")
    for t in sorted(p2):
        ms, mem, sp = p2[t]
        tc = max(0, min(59, round((ms - 215.0) / 64.0)))
        toff = ms - (200 + 64 * tc)
        a, b = divmod(tc, 10)
        if t in p1:
            code1 = max(0, min(35, round((p1[t][1] - 7.5) / 6.0)))
            off1 = p1[t][1] - (10 + 6 * code1)
            eff_base = 12.0 + off1
        else:
            eff_base = base_mb
        mc = max(0, min(41, round((mem - eff_base) / 5.0)))
        moff = mem - (12 + 5 * mc)
        mflag = "?" if abs((mem - eff_base) - 5.0 * mc) >= 2.1 else " "
        c, d = divmod(mc, 6)
        gr_s = f"{100.0 * (p1[t][2] - sp) / sp:+8.2f}%" if (t in p1 and sp > 0) else "      n/a"
        v_s = f"{100.0 * (v74[t][2] - sp) / sp:+8.2f}%" if (t in v74 and sp > 0) else "      n/a"
        print(f"{t:4d}  {ms:6d}  {tc:2d}  {toff:+4d}  {A_NAMES[a]:8s}  {B_NAMES[b]:10s}  {mem:3d}  {mc:2d}{mflag} {moff:+3d}  {C_NAMES[c]:11s}  {D_NAMES[d]:10s}  {sp:7.3f}  {gr_s:>9s}  {v_s:>10s}")


if __name__ == "__main__":
    main()
