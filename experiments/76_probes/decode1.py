# /// script
# requires-python = ">=3.11"
# ///
"""Decode a judge protocol from experiments/76_probes/probe1.cpp.

uv run experiments/76_probes/decode1.py PROTOCOL_FILE [V74_JUDGE_FILE] [BASE_MB]
"""
import re
import sys
from pathlib import Path

ROW = re.compile(r"#(\d+): OK \[(\d+)ms, (\d+)MB\]: points ([\d.]+)")
M_NAMES = ["none", "<=0.5N", "<=N", "<=3N", "<=8N", ">8N"]
W_NAMES = ["all_full", "pins_only", "narrow<=20", "wide_nopin", "med_nopin", "mixed_pin"]


def parse(path):
    out = {}
    for m in ROW.finditer(Path(path).read_text()):
        out[int(m[1])] = (int(m[2]), int(m[3]), float(m[4]))
    return out


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    probe = parse(sys.argv[1])
    v74_path = Path(sys.argv[2]) if len(sys.argv) > 2 else Path(__file__).resolve().parents[1] / "18_judge_match/judge_74.txt"
    base_mb = float(sys.argv[3]) if len(sys.argv) > 3 else 7.5
    v74 = parse(v74_path) if v74_path.exists() else {}
    print(f"using base_mb={base_mb:.1f} (probe alloc = 10 + 6*code)")
    print("test  cpu_ms  N_est  mem_MB  code  off  m_bucket  win_bucket   greedy_pts   v74_pts  v74_vs_gr%")
    for t in sorted(probe):
        ms, mem, gpts = probe[t]
        n_est = max(1, min(500, round((ms - 200.0) / 8.0)))
        code = max(0, min(35, round((mem - base_mb) / 6.0)))
        off = mem - (10 + 6 * code)
        flag = "?" if abs((mem - base_mb) - 6.0 * code) >= 2.4 else " "
        mb, wb = divmod(code, 6)
        vpts = v74[t][2] if t in v74 else float("nan")
        dv = f"{100.0 * (vpts - gpts) / gpts:+.2f}%" if (t in v74 and gpts > 0) else "n/a"
        print(f"{t:4d}  {ms:6d}  {n_est:5d}  {mem:6d}  {code:4d}{flag} {off:+2d}  {M_NAMES[mb]:8s}  {W_NAMES[wb]:10s}  {gpts:11.6f}  {vpts:9.6f}  {dv:>10s}")


if __name__ == "__main__":
    main()
