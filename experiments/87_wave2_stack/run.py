import math
import statistics
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from mirror_bench import bench, summary

WORK = ROOT / "scratch" / HERE.name
WORK.mkdir(parents=True, exist_ok=True)


def must_replace(text, old, new, label):
    assert text.count(old) == 1, f"{label}: expected 1 match, got {text.count(old)}"
    return text.replace(old, new, 1)


def apply_sym_best_mv(code):
    old1 = (
        "   for(int L=1;L<=3;++L)go(t+1,pc-1,pc+L-1);\n"
        "   ld(v,[&](int k){if(k>=pc)go(t+1,pc-1,k);});\n"
        "   fw(o[pc-1],[&](int q){if(q-1>=pc)go(t+1,pc-1,q-1);});\n"
    )
    new1 = old1 + (
        "   if(weak_links){\n"
        "    for(int L=1;L<=3;++L)go(t-L+1,t,pc-1);\n"
        "    ld(v,[&](int p){if(p+1<=t)go(p+1,t,pc-1);});\n"
        "    fw(o[pc-1],[&](int q){if(q<=t)go(q,t,pc-1);});\n"
        "   }\n"
    )
    old2 = (
        "   for(int L=1;L<=3;++L)go(pc-L+1,pc,t);\n"
        "   fw(u,[&](int i){if(i<=pc)go(i,pc,t);});\n"
        "   ld(o[pc+1],[&](int p){if(p+1<=pc)go(p+1,pc,t);});\n"
    )
    new2 = old2 + (
        "   if(weak_links){\n"
        "    for(int L=1;L<=3;++L)go(pc+1,t,t+L);\n"
        "    ld(o[pc+1],[&](int p){if(p>t)go(pc+1,t,p);});\n"
        "    fw(u,[&](int q){if(q-1>t)go(pc+1,t,q-1);});\n"
        "   }\n"
    )
    code = must_replace(code, old1, new1, "sym1")
    code = must_replace(code, old2, new2, "sym2")
    return code


def apply_w3_scan(code):
    old = (
        "  }else if(fl){\n"
        "   int a=weak_links&&((r>>22)&1)?s.ord[weak(rng.below(n-1))]:rng.below(n);if(!ncnt[a])continue;\n"
        "   int b=nof[size_t(a)*LS+int(((r>>24)&255)*ncnt[a]>>8)],pa=s.pos[a],pb=s.pos[b];\n"
        "   if(pb==pa+1)continue;\n"
        "   int L=1+int((r>>32)%3),pk=int((r>>40)&255);la=a,lb=b,lln=L;\n"
        "   bool sd=(r>>34)&1,si=(r>>35)&1,wh=(r>>36)&1;\n"
        "   auto ld=[&](int x){return pcnt[x]?s.pos[pof[size_t(x)*LS+(pk*pcnt[x]>>8)]]:-9;};\n"
        "   auto fw=[&](int x){return ncnt[x]?s.pos[nof[size_t(x)*LS+(pk*ncnt[x]>>8)]]:-9;};\n"
        "   if(pb>pa){\n"
        "    if(si){i=pa+1,j=pb-1,k=!sd?pb+L-1:wh?ld(s.ord[i]):fw(s.ord[j])-1;if(k<pb||k>=n)continue;}\n"
        "    else{j=pa,k=pb-1,i=!sd?pa-L+1:wh?ld(s.ord[j+1])+1:fw(s.ord[k]);if(i<0||i>pa)continue;}\n"
        "   }else{\n"
        "    i=pb,k=pa;\n"
        "    if(!sd)j=si?pb+L-1:pa-L;else if(wh)j=i>0?fw(s.ord[i-1])-1:-1;else j=k+1<n?ld(s.ord[k+1]):-1;\n"
        "    if(j<pb||j>=pa)continue;\n"
        "   }\n"
    )
    new = (
        "  }else if(fl){\n"
        "   u64 qfl=rng.next();\n"
        "   int a=weak_links&&((r>>22)&1)?s.ord[weak(rng.below(n-1))]:rng.below(n);if(!ncnt[a])continue;\n"
        "   int b=nof[size_t(a)*LS+int(((r>>24)&255)*ncnt[a]>>8)],pa=s.pos[a],pb=s.pos[b];\n"
        "   if(pb==pa+1)continue;\n"
        "   int L=1+int((r>>32)%3),pk=int((r>>40)&255);la=a,lb=b,lln=L;\n"
        "   bool sd=(r>>34)&1,si=(r>>35)&1,wh=(r>>36)&1;\n"
        "   auto ld=[&](int x){return pcnt[x]?s.pos[pof[size_t(x)*LS+(pk*pcnt[x]>>8)]]:-9;};\n"
        "   auto fw=[&](int x){return ncnt[x]?s.pos[nof[size_t(x)*LS+(pk*ncnt[x]>>8)]]:-9;};\n"
        "   auto wscan=[&](int l,int h){\n"
        "    if(l>h)return l;\n"
        "    int bt=l;double bs=link_score(l);\n"
        "    for(int x=l+1;x<=h;++x){double v=link_score(x);if(v<bs)bs=v,bt=x;}\n"
        "    return bt;\n"
        "   };\n"
        "   bool w3=weak_links&&((qfl>>4)&3)==0;\n"
        "   if(pb>pa){\n"
        "    if(si){i=pa+1,j=pb-1,k=w3?wscan(pb,min(n-1,pb+24)):!sd?pb+L-1:wh?ld(s.ord[i]):fw(s.ord[j])-1;if(k<pb||k>=n)continue;}\n"
        "    else{j=pa,k=pb-1,i=w3?wscan(max(-1,pa-24),pa-1)+1:!sd?pa-L+1:wh?ld(s.ord[j+1])+1:fw(s.ord[k]);if(i<0||i>pa)continue;}\n"
        "   }else{\n"
        "    i=pb,k=pa;\n"
        "    if(w3)j=si?wscan(pb,min(pa-1,pb+24)):wscan(max(pb,pa-24),pa-1);\n"
        "    else if(!sd)j=si?pb+L-1:pa-L;else if(wh)j=i>0?fw(s.ord[i-1])-1:-1;else j=k+1<n?ld(s.ord[k+1]):-1;\n"
        "    if(j<pb||j>=pa)continue;\n"
        "   }\n"
    )
    return must_replace(code, old, new, "w3_scan")


def apply_frag_fix(code):
    old = (
        "   int t=(r>>28)&1?a:b;\n"
        "   int lo0=max(-1,t-60),hi0=min(n-1,t+60);\n"
        "   int d=lo0+rng.below(hi0-lo0+1);\n"
        "   if((r>>32)&1){\n"
        "    for(int q=0;q<3;++q){\n"
        "     int x=lo0+rng.below(hi0-lo0+1);\n"
        "     if(link_score(x)<link_score(d))d=x;\n"
        "    }\n"
        "   }else{\n"
        "    int x=s.ord[t];\n"
        "    if(!ncnt[x])continue;\n"
        "    d=s.pos[nof[size_t(x)*LS+rng.below(ncnt[x])]]-1;\n"
        "   }\n"
        "   if(a==d||b==d)continue;\n"
    )
    new = (
        "   u64 qf=rng.next();\n"
        "   int d=-9;\n"
        "   if(qf&1){\n"
        "    int t=(qf&2)?a:b;\n"
        "    int lo0=max(-1,t-60),hi0=min(n-1,t+60);\n"
        "    d=lo0+rng.below(hi0-lo0+1);\n"
        "    for(int q=0;q<3;++q){\n"
        "     int x=lo0+rng.below(hi0-lo0+1);\n"
        "     if(link_score(x)<link_score(d))d=x;\n"
        "    }\n"
        "   }else if(qf&4){\n"
        "    if(qf&8){\n"
        "     int x=s.ord[a+1];\n"
        "     if(!pcnt[x])continue;\n"
        "     d=s.pos[pof[size_t(x)*LS+rng.below(pcnt[x])]];\n"
        "    }else{\n"
        "     int x=s.ord[b];\n"
        "     if(!ncnt[x])continue;\n"
        "     d=s.pos[nof[size_t(x)*LS+rng.below(ncnt[x])]]-1;\n"
        "    }\n"
        "    if(d>=a&&d<=b)continue;\n"
        "   }else{\n"
        "    if(qf&8){\n"
        "     int x=s.ord[a];\n"
        "     if(!ncnt[x])continue;\n"
        "     d=s.pos[nof[size_t(x)*LS+rng.below(ncnt[x])]]-1;\n"
        "    }else{\n"
        "     if(b+1>=n)continue;\n"
        "     int x=s.ord[b+1];\n"
        "     if(!pcnt[x])continue;\n"
        "     d=s.pos[pof[size_t(x)*LS+rng.below(pcnt[x])]];\n"
        "    }\n"
        "    if(d<=a||d>=b)continue;\n"
        "   }\n"
        "   if(a==d||b==d||d<-1||d>=n)continue;\n"
    )
    return must_replace(code, old, new, "frag_fix")


def apply_cool_cd24(code):
    code = must_replace(
        code,
        " for(int dp=0;dp<CD;++dp){\n",
        " int lim_cd=weak_links?24:CD;\n for(int dp=0;dp<lim_cd;++dp){\n",
        "cd24",
    )
    code = must_replace(
        code,
        " double th=hot*sc,tc=COLD*sc,tmp=th,",
        " double h0=(weak_links&&hot>0.15)?0.15:hot;\n double th=h0*sc,tc=COLD*sc,tmp=th,",
        "hot15",
    )
    code = must_replace(
        code,
        "tmp=th*pow(tc/th,usl?0.40*fr+0.60*pow(fr,12):fr);",
        "tmp=th*pow(tc/th,usl?(weak_links?0.55*fr+0.45*pow(fr,8):0.40*fr+0.60*pow(fr,12)):fr);",
        "cool_exp",
    )
    return code


def apply_raw_av_l01(code, cn_expr=None, use_fr=False):
    if use_fr:
        code = must_replace(
            code,
            "void build_lists_pos(const State& s,bool um){",
            "void build_lists_pos(const State& s,bool um,double fr=0.0){",
            "blp_sig",
        )
        code = must_replace(
            code,
            "    build_lists_pos(s,ucf),nxl+=lstep;",
            "    build_lists_pos(s,ucf,fr),nxl+=lstep;",
            "blp_call",
        )
    code = must_replace(
        code,
        " if(weak_links){\n",
        " static vd raw_av;\n if(weak_links){\n  raw_av=av;\n",
        "raw_save",
    )
    old_hd = (
        "  int tp=*min_element(ls,ls+sz,cmp);\n"
        "  hd=fl?av[a*n+tp]:av[tp*n+a];\n"
    )
    new_hd = (
        "  int tp=ls[0];\n"
        "  const vd& rv=weak_links?raw_av:av;\n"
        "  double bv=fl?rv[a*n+tp]:rv[tp*n+a];\n"
        "  for(int q=1;q<sz;++q){\n"
        "   int x=ls[q];double vx=fl?rv[a*n+x]:rv[x*n+a];\n"
        "   if(vx>bv)bv=vx,tp=x;\n"
        "  }\n"
        "  hd=bv;\n"
    )
    code = must_replace(code, old_hd, new_hd, "raw_hd")
    if cn_expr is not None:
        code = must_replace(
            code,
            "  cn=min(LS,sz);partial_sort(ls,ls+cn,ls+sz,cmp);copy(ls,ls+cn,o);\n",
            f"  cn=min({cn_expr},sz);partial_sort(ls,ls+cn,ls+sz,cmp);copy(ls,ls+cn,o);\n",
            "cn_expr",
        )
    code = must_replace(
        code,
        " for(int a=0;a<n;++a)fill(a,true,&nof[size_t(a)*LS],ncnt[a],outb[a]),fill(a,false,&pof[size_t(a)*LS],pcnt[a],inb[a]);\n",
        " for(int a=0;a<n;++a)fill(a,true,&nof[size_t(a)*LS],ncnt[a],outb[a]),fill(a,false,&pof[size_t(a)*LS],pcnt[a],inb[a]);\n if(weak_links)av.swap(raw_av);\n",
        "raw_swap",
    )
    code = must_replace(
        code,
        "double bg=elapsed(),sp=max(until-bg,1e-3),lstep=sp<0.5?0.15:0.02,nxl=lstep;",
        "double bg=elapsed(),sp=max(until-bg,1e-3),lstep=sp<0.5?0.15:(weak_links?0.01:0.02),nxl=lstep;",
        "lstep01",
    )
    return code


def apply_lsc(code, k):
    old = (
        " auto fw=[&](int x,auto&& f){for(int h=0;h<ncnt[x];++h)f(s.pos[nof[size_t(x)*LS+h]]);};\n"
        " auto ld=[&](int x,auto&& f){for(int h=0;h<pcnt[x];++h)f(s.pos[pof[size_t(x)*LS+h]]);};\n"
    )
    new = (
        f" auto fw=[&](int x,auto&& f){{int lm=min(ncnt[x],weak_links?{k}:LS);for(int h=0;h<lm;++h)f(s.pos[nof[size_t(x)*LS+h]]);}};\n"
        f" auto ld=[&](int x,auto&& f){{int lm=min(pcnt[x],weak_links?{k}:LS);for(int h=0;h<lm;++h)f(s.pos[pof[size_t(x)*LS+h]]);}};\n"
    )
    return must_replace(code, old, new, f"lsc{k}")


def make_core(base, use_frag=True, lsc=6, cn_expr=None, use_fr=False):
    c = apply_sym_best_mv(base)
    c = apply_w3_scan(c)
    if use_frag:
        c = apply_frag_fix(c)
    c = apply_cool_cd24(c)
    c = apply_raw_av_l01(c, cn_expr=cn_expr, use_fr=use_fr)
    if lsc is not None:
        c = apply_lsc(c, lsc)
    return c


def apply_ex_fallback(code):
    ex_src = (ROOT / "scratch/w2_exchange/b1_ex_xswap.cpp").read_text()
    s0 = ex_src.index("\nstruct Placement{int pos=-1;ll c=0,g=0,e=0;};")
    s1 = ex_src.index("\nbool try_xswap(State& s,int a,int b,int L,double ib,double th,double cur,double& no){")
    ex_defs = ex_src[s0:s1]
    code = must_replace(
        code,
        "bool weak_links=false;\n",
        "bool weak_links=false,dense_dag=false;\n",
        "dense_flag",
    )
    code = must_replace(
        code,
        "   weak_links=!ch&&risk<800LL*n*(n-1)&&(0.5*double(tw)-double(cmin))<0.50*double(B);\n",
        "   weak_links=!ch&&risk<800LL*n*(n-1)&&(0.5*double(tw)-double(cmin))<0.50*double(B);\n   int ec=0;for(int a=0;a<n;++a)ec+=int(succ[a].size());\n   dense_dag=ec>2*n;\n",
        "dense_init",
    )
    code = must_replace(
        code,
        "\nbool try_xswap(State& s,int a,int b,int L,double ib,double th,double cur,double& no){",
        ex_defs + "\nbool try_xswap(State& s,int a,int b,int L,double ib,double th,double cur,double& no){",
        "ex_defs",
    )
    old_end = (
        "  s.refresh(si,sj+L-1),s.G+=d.g,s.E+=d.e,s.C+=d.c,no=nv;\n"
        "  return true;\n"
        " }\n"
        " return false;\n"
        "}"
    )
    new_end = (
        "  s.refresh(si,sj+L-1),s.G+=d.g,s.E+=d.e,s.C+=d.c,no=nv;\n"
        "  return true;\n"
        " }\n"
        " if(weak_links&&!dense_dag&&n>=8&&L>=1&&L<=4){\n"
        "  int si=min(pa,pb),sj=max(pa,pb);\n"
        "  if(exchange_uneq(s,si,sj,L,L,12,iq,ib,cur+th)){no=val_of(s.G,s.E,s.C);return true;}\n"
        "  if(pa<pb&&exchange_uneq(s,pa+1,pb,L,L,12,iq,ib,cur+th)){no=val_of(s.G,s.E,s.C);return true;}\n"
        "  if(pb<pa&&exchange_uneq(s,pb,pa+1,L,L,12,iq,ib,cur+th)){no=val_of(s.G,s.E,s.C);return true;}\n"
        " }\n"
        " return false;\n"
        "}"
    )
    return must_replace(code, old_end, new_end, "ex_call")


def apply_pe125_nopin(code):
    code = must_replace(
        code,
        "bool weak_links=false",
        "bool weak_links=false,has_pin=false",
        "pin_flag",
    )
    code = must_replace(
        code,
        "   weak_links=!ch&&risk<800LL*n*(n-1)&&(0.5*double(tw)-double(cmin))<0.50*double(B);\n",
        "   weak_links=!ch&&risk<800LL*n*(n-1)&&(0.5*double(tw)-double(cmin))<0.50*double(B);\n   has_pin=false;for(int a=0;a<n;++a)has_pin|=lo[a]==hi[a];\n",
        "pin_init",
    )
    code = must_replace(
        code,
        "  if(int((r>>30)%PE)==0){\n",
        "  if(int((r>>30)%(weak_links&&!has_pin?125:PE))==0){\n",
        "pe_call",
    )
    return code


def apply_vlsn_rp(code):
    code = must_replace(
        code,
        " RR round(const State& s,int sm,double mu,Rng& rng,double dl){",
        " RR round(const State& s,int sm,double mu,Rng& rng,double dl,bool rp=false){",
        "vrp_sig",
    )
    code = must_replace(
        code,
        "  if(!part(s,sm,rng))return rs;\n",
        "  if(!rp){if(!part(s,sm,rng))return rs;}\n  else{\n   for(int g=0;g<G;++g){\n    const vi& m=mem[g];ll bg=0,be=0,bd=0,os=0;int pv=lw[g];\n    for(int a:m){if(pv>=0)bg+=sv(pv*n+a),be+=rv(pv*n+a);bd+=os*pin[a],os+=O[a],pv=a;}\n    if(rw[g]>=0&&pv>=0)bg+=sv(pv*n+rw[g]),be+=rv(pv*n+rw[g]);\n    bt[g]=lam*double(bg)-2e-6*double(be)-ib*double(bd);\n   }\n  }\n",
        "vrp_body",
    )
    code = must_replace(
        code,
        "   if(!rs.imp&&rs.bb&&elapsed()<vdl)rs=bv.round(s,sm,1.6,rng,vdl);\n",
        "   if(!rs.imp&&rs.bb&&elapsed()<vdl)rs=bv.round(s,sm,1.6,rng,vdl,true);\n",
        "vrp_call",
    )
    return code


def stats(rows):
    diff = [r["points"] - r["base"] for r in rows]
    tot = 100 * sum(diff) / sum(r["base"] for r in rows)
    mn = statistics.mean(diff)
    se = statistics.stdev(diff) / math.sqrt(len(diff)) if len(diff) > 1 else 0.0
    wins = sum(d > 0 for d in diff)
    return wins, len(rows), tot, mn, se, max(r["seconds"] for r in rows)


def write_src(name, text):
    p = WORK / f"{name}.cpp"
    p.write_text(text)
    return p


def build_core_map(base):
    return {
        "core_lsc6": make_core(base, True, 6, None, False),
        "core_lsc4": make_core(base, True, 4, None, False),
        "core_ls4to8": make_core(base, True, 6, "weak_links&&fr<0.70?4:LS", True),
        "core_ls4": make_core(base, True, None, "weak_links?4:LS", False),
        "core_lsc6_oldfrag": make_core(base, False, 6, None, False),
    }


def main():
    stage = sys.argv[1]
    base = (ROOT / "solver/main.cpp").read_text()
    cores = build_core_map(base)

    if stage == "a1":
        sources = {"base": write_src("base", base)}
        for k, v in cores.items():
            sources[k] = write_src(k, v)
        scr = bench(WORK, sources, "mirror3", select=lambda r: int(r["seed"]) % 4 == 0, tag="a1_screen")
        ranked = sorted(cores.keys(), key=lambda k: stats(scr[k])[2], reverse=True)
        print("\nA1 ranking:", [(k, f"{stats(scr[k])[2]:+.4f}%", f"{stats(scr[k])[0]}/25") for k in ranked])

    elif stage == "a2":
        core_name = sys.argv[2]
        assert core_name in cores
        c = cores[core_name]
        variants = {
            "core_best": c,
            "plus_ex": apply_ex_fallback(c),
            "plus_pe125": apply_pe125_nopin(c),
            "plus_ex_pe": apply_pe125_nopin(apply_ex_fallback(c)),
            "plus_all_vlsn": apply_vlsn_rp(apply_pe125_nopin(apply_ex_fallback(c))),
        }
        sources = {"base": write_src("base", base)}
        for k, v in variants.items():
            sources[k] = write_src(k, v)
        scr = bench(WORK, sources, "mirror3", select=lambda r: int(r["seed"]) % 4 == 0, tag="a2_screen")
        ranked = sorted(variants.keys(), key=lambda k: stats(scr[k])[2], reverse=True)
        print("\nA2 ranking:", [(k, f"{stats(scr[k])[2]:+.4f}%", f"{stats(scr[k])[0]}/25") for k in ranked])

    elif stage == "b":
        core_name = sys.argv[2]
        extras = sys.argv[3:]
        c = cores[core_name]
        vmap = {
            "core_best": c,
            "plus_ex": apply_ex_fallback(c),
            "plus_pe125": apply_pe125_nopin(c),
            "plus_ex_pe": apply_pe125_nopin(apply_ex_fallback(c)),
            "plus_all_vlsn": apply_vlsn_rp(apply_pe125_nopin(apply_ex_fallback(c))),
        }
        chosen = ["core_best", *extras]
        sources = {"base": write_src("base", base)}
        for k in chosen:
            sources[k] = write_src(k, vmap[k])
        fr = bench(WORK, sources, "mirror3", select=lambda r: int(r["seed"]) % 4 != 0, tag="b_fresh")
        print("\n=== COMBINED ALL 100 (a2_screen + b_fresh) ===")
        import csv
        a2_rows = list(csv.DictReader((WORK / "mirror3_a2_screen.tsv").open(), delimiter="\t"))
        for k in chosen:
            s_rows = [dict(r, base=float(r["base"]), points=float(r["points"]), seconds=float(r["seconds"]))
                      for r in a2_rows if r["solver"] == k]
            comb = s_rows + fr[k]
            print(f"combined {k} vs fresh v86")
            summary(comb)

    elif stage == "c":
        winner = sys.argv[2]
        src = WORK / f"{winner}.cpp"
        assert src.exists()
        pair = {"base": write_src("base", base), winner: src}
        for ds in ("mirror2", "mirror"):
            bench(WORK, pair, ds, tag="c_safety")


if __name__ == "__main__":
    main()
