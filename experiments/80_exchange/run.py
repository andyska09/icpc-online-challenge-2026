import subprocess
import sys
from pathlib import Path

from check import check

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from mirror_bench import bench, summary

WORK = ROOT / "scratch" / HERE.name
WORK.mkdir(parents=True, exist_ok=True)
original = subprocess.check_output(["git", "show", "2270616:solver/main.cpp"], text=True)
extra = (HERE / "exchange.hpp").read_text()
draw = """  if(n>=8&&(r>>24)%RATE==0){
   int len=1+int((r>>39)%3);
   int f=rng.below(n-len+1),t=rng.below(n-len+1);
   if(f>t)swap(f,t);
   if(exchange_blocks(s,f,t,len,iq,ib,cur+tmp*lu[r&65535]))
    cur=val_of(s.G,s.E,s.C),iq=1.0/max(double(Q_SUM+s.G),1e-9),save(0);
   continue;
  }
"""
solvers = {}
for rate in (8, 48):
    name = f"exchange{rate}"
    source = original.replace("vi anneal(", extra + "\nvi anneal(")
    trigger = "  if(int((r>>30)%PE)==0){"
    assert source.count(trigger) == 1
    source = source.replace(trigger, draw.replace("RATE", str(rate)) + trigger)
    solvers[name] = WORK / f"{name}.cpp"
    solvers[name].write_text(source)
check()
first = bench(WORK, solvers, select=lambda r: int(r["seed"]) % 4 == 0)
fresh = bench(WORK, {"exchange8": solvers["exchange8"]}, select=lambda r: int(r["seed"]) % 4 != 0, tag="fresh")
print("exchange8 on all cases")
summary(first["exchange8"] + fresh["exchange8"])
