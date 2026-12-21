import csv
import math
import statistics
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from mirror_bench import bench, summary

WORK = ROOT / "scratch" / HERE.name
WORK.mkdir(parents=True, exist_ok=True)


def make_variants():
    base_code = subprocess.check_output(["git", "show", "2270616:solver/main.cpp"]).decode()
    comb_code = (ROOT / "experiments/85_combined/main.cpp").read_text()

    old_gate = (
        "  if(n>=8&&drag_on&&!all_full){\n"
        "   ll gain=0,risk=0;\n"
        "   for(int e=0;e<n*n;++e)gain+=sv(e),risk+=rv(e);\n"
        "   weak_links=risk<800LL*n*(n-1);\n"
        "   sparse_gain=weak_links&&n>=200&&gain<25000LL*n*(n-1);\n"
        "   for(int a=0;a<n;++a)if(lo[a]==hi[a])sparse_gain=false;\n"
        "  }\n"
        "  vi gr=greedy_ord(1.0/max(double(Q_SUM+st.G),1.0));\n"
        "  if(!gr.empty()&&pts_of(gr)>pts_of(ord))ord=gr;\n"
        "  rlist=only_prec(),slow=drag_on||!all_full,cf=slow&&pinned_chains();\n"
    )
    new_gate = (
        "  vi gr=greedy_ord(1.0/max(double(Q_SUM+st.G),1.0));\n"
        "  if(!gr.empty()&&pts_of(gr)>pts_of(ord))ord=gr;\n"
        "  rlist=only_prec(),slow=drag_on||!all_full,cf=slow&&pinned_chains();\n"
        "  if(n>=8&&drag_on&&!all_full&&!cf){\n"
        "   ll gain=0,risk=0;\n"
        "   for(int e=0;e<n*n;++e)gain+=sv(e),risk+=rv(e);\n"
        "   weak_links=risk<800LL*n*(n-1);\n"
        "   sparse_gain=weak_links&&n>=200&&gain<25000LL*n*(n-1);\n"
        "   for(int a=0;a<n;++a)if(lo[a]==hi[a])sparse_gain=false;\n"
        "  }\n"
    )
    assert old_gate in comb_code, "old_gate missing"
    unified = comb_code.replace(old_gate, new_gate, 1)
    assert " if(sparse_gain){\n  vd left(n),right(n);" in unified, "list gate missing"
    unified = unified.replace(" if(sparse_gain){\n  vd left(n),right(n);", " if(weak_links){\n  vd left(n),right(n);", 1)
    assert "  if(weak_links&&!sparse_gain&&((r>>24)&7)==0){" in unified, "exchange gate missing"

    ex_block_start = "\nstruct Placement{int pos=-1;ll c=0,g=0,e=0;};"
    ex_block_end = "vi anneal(const vi& start,double until,double hot,bool ucf,bool usl){"
    s0 = unified.index(ex_block_start)
    s1 = unified.index(ex_block_end)
    ex_call = (
        "  if(weak_links&&!sparse_gain&&((r>>24)&7)==0){\n"
        "   int len=1+int((r>>39)%3);\n"
        "   int f=rng.below(n-len+1),t=rng.below(n-len+1);\n"
        "   if(f>t)swap(f,t);\n"
        "   if(exchange_blocks(s,f,t,len,iq,ib,cur+tmp*lu[r&65535]))\n"
        "    cur=val_of(s.G,s.E,s.C),iq=1.0/max(double(Q_SUM+s.G),1e-9),save(0);\n"
        "   continue;\n"
        "  }\n"
    )
    assert ex_call in unified, "ex_call missing"
    both_all = (unified[:s0] + "\n" + unified[s1:]).replace(ex_call, "", 1)
    both_ex32 = unified.replace("((r>>24)&7)==0", "((r>>24)&31)==0", 1)
    both_ex16 = unified.replace("((r>>24)&7)==0", "((r>>24)&15)==0", 1)

    paths = {}
    for name, text in {
        "base": base_code,
        "both_all": both_all,
        "both_ex32": both_ex32,
        "both_ex16": both_ex16,
    }.items():
        p = WORK / f"{name}.cpp"
        p.write_text(text)
        paths[name] = p
    return paths


def stats(rows):
    diff = [r["points"] - r["base"] for r in rows]
    total_pct = 100 * sum(diff) / sum(r["base"] for r in rows)
    mean = statistics.mean(diff)
    se = statistics.stdev(diff) / math.sqrt(len(diff)) if len(diff) > 1 else 0.0
    wins = sum(d > 0 for d in diff)
    max_t = max(r["seconds"] for r in rows)
    return wins, len(rows), total_pct, mean, se, max_t


def combine_tsv(screen_grouped, fresh_grouped, keys):
    print("\n=== COMBINED ALL 100 MIRROR3 ===")
    for k in keys:
        rows = screen_grouped[k] + fresh_grouped[k]
        print(f"combined {k} vs fresh v74")
        summary(rows)


def main():
    stage = sys.argv[1] if len(sys.argv) > 1 else "ab"
    paths = make_variants()
    if stage in ("ab", "screen"):
        scr = bench(WORK, paths, "mirror3", select=lambda r: int(r["seed"]) % 4 == 0, tag="screen")
        ranked = sorted(["both_ex32", "both_ex16"], key=lambda k: stats(scr[k])[2], reverse=True)
        top_ex = ranked[0]
        print(f"\nStage A top exchange variant: {top_ex}")
        if stage == "screen":
            return
        fresh_keys = {"base": paths["base"], "both_all": paths["both_all"], top_ex: paths[top_ex]}
        fr = bench(WORK, fresh_keys, "mirror3", select=lambda r: int(r["seed"]) % 4 != 0, tag="fresh")
        combine_tsv(scr, fr, ["both_all", top_ex])
    elif stage == "safety":
        winner = sys.argv[2]
        assert winner in ("both_all", "both_ex32", "both_ex16")
        pair = {"base": paths["base"], winner: paths[winner]}
        for ds in ("mirror2", "mirror"):
            bench(WORK, pair, ds, tag="safety")


if __name__ == "__main__":
    main()
