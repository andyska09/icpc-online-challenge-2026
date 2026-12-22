#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef far
#undef near
#undef small
static inline double cpu_seconds(){
 FILETIME ct,et,kt,ut;
 if(!GetProcessTimes(GetCurrentProcess(),&ct,&et,&kt,&ut))return -1.0;
 ULARGE_INTEGER k,u;
 k.LowPart=kt.dwLowDateTime,k.HighPart=kt.dwHighDateTime;
 u.LowPart=ut.dwLowDateTime,u.HighPart=ut.dwHighDateTime;
 return double(k.QuadPart+u.QuadPart)*1e-7;
}
#endif

using namespace std;
using ll=long long;
using u64=uint64_t;
using vi=vector<int>;
using vl=vector<ll>;
using vd=vector<double>;
using vc=vector<char>;
inline int ctz(u64 x){return countr_zero(x);}
inline int clz(u64 x){return countl_zero(x);}
inline int popc(unsigned x){return popcount(x);}

bool weak_links=false,dense_dag=false,sw_in_ch=false;
#ifdef _WIN32
double TIME_LIMIT=4.55;
#else
double TIME_LIMIT=4.30;
#endif
constexpr double CR=0.05,CF=0.05,RE=0.7,CH=0.1,HOT=0.3,COLD=0.001,CW=1.0,HOT2=0.03,HOTP=0.015;
constexpr int LSH=50,CE=300,CD=12,DS=10,DR=64,SS=50,MP=8,PE=1000,PS=4;
constexpr int MAX_RUN=3,MAX_S=8,MAX_K=14,WB=24,FAN=16;
constexpr double NINF=-1e300;
const auto START=chrono::steady_clock::now();
#ifdef _WIN32
double elapsed(){
 double wall=chrono::duration<double>(chrono::steady_clock::now()-START).count();
 if(wall>=7.5)return 1e9;
 double cpu=cpu_seconds();
 return cpu<0.0?wall:cpu;
}
#else
double elapsed(){return chrono::duration<double>(chrono::steady_clock::now()-START).count();}
#endif

struct Reader{
 vector<char> buf;
 size_t p=0;
 Reader(){
  char ch[1<<16];
  size_t g;
  while((g=fread(ch,1,sizeof ch,stdin))>0)buf.insert(buf.end(),ch,ch+g);
 }
 bool dig()const{return p<buf.size()&&buf[p]>='0'&&buf[p]<='9';}
 ll gi(){
  while(p<buf.size()&&!dig())++p;
  ll v=0;
  while(dig())v=v*10+(buf[p++]-'0');
  return v;
 }
 ll gm(){
  ll v=gi()*1000;
  if(p<buf.size()&&buf[p]=='.'){
   ++p;
   for(ll s=100;dig();s/=10)v+=(buf[p++]-'0')*s;
  }
  return v;
 }
};

int n,words,LS=8;
ll L0,B,Q_SUM;
vl Q,O,pin,pout;
vector<uint32_t> SR;
vector<vi> succ,pred;
vc edge,arc_ok,arc_ok_b;
vi lo,hi,glo,ghi;
vector<u64> rset,fset;
double weight=1;
bool cf=false,slow=false,drag_on=false,all_full=false,rlist=false;
vd pen,outb,inb;vector<float> av;
vi nof,pof,ncnt,pcnt,slo,shi,dseg;
vc din;

inline int sv(int e){return int(SR[e]&0x1FFFF);}
inline int rv(int e){return int(SR[e]>>17&0x7FFF);}
inline bool has(const vector<u64>& s,int u,int v){return s[size_t(u)*words+(v>>6)]>>(v&63)&1;}
inline bool smith(int a,int b){return O[a]*pin[b]<O[b]*pin[a];}
inline bool is_full(int a){return ghi[a]-glo[a]==n-1;}
inline double val_of(ll g,ll e,ll c){return log(max(double(Q_SUM+g),1e-9))-2e-6*double(e)-weight*double(c)/double(B);}

void read_input(){
 Reader in;
 n=int(in.gi()),L0=in.gi(),B=in.gi();
 Q.resize(n),O.resize(n),pin.resize(n),pout.resize(n);
 for(int i=0;i<n;++i)Q[i]=in.gm(),O[i]=in.gi(),pin[i]=in.gi(),pout[i]=in.gi();
 SR.resize(size_t(n)*n);
 for(auto& s:SR)s=uint32_t(in.gm());
 for(auto& s:SR)s|=uint32_t(in.gm())<<17;
 int m=int(in.gi());
 succ.assign(n,{}),pred.assign(n,{}),edge.assign(size_t(n)*n,0);
 for(int e=0;e<m;++e){
  int u=int(in.gi())-1,v=int(in.gi())-1;
  succ[u].push_back(v),pred[v].push_back(u),edge[u*n+v]=1;
 }
 lo.resize(n),hi.resize(n);
 for(int i=0;i<n;++i)lo[i]=int(in.gi())-1,hi[i]=int(in.gi())-1;
}

void tighten(){
 vi w(n),tp;
 for(int v=0;v<n;++v)if(!(w[v]=int(pred[v].size())))tp.push_back(v);
 for(size_t k=0;k<tp.size();++k)for(int v:succ[tp[k]])if(!--w[v])tp.push_back(v);
 for(int u:tp)for(int v:succ[u])lo[v]=max(lo[v],lo[u]+1);
 for(auto u=tp.rbegin();u!=tp.rend();++u)for(int v:succ[*u])hi[*u]=min(hi[*u],hi[v]-1);
}

ll cost_of(const vi& ord){
 ll tk=L0,c=0;
 for(int a:ord)c+=pin[a]*tk+pout[a]*O[a],tk+=O[a];
 return c;
}

bool order_ok(const vi& ord,const vi& L,const vi& H,bool fe){
 if(int(ord.size())!=n)return false;
 vi at(n,-1);
 for(int k=0;k<n;++k){
  int a=ord[k];
  if(a<0||a>=n||at[a]>=0||k<L[a]||k>H[a])return false;
  at[a]=k;
 }
 if(fe){
  for(int a=0;a<n;++a)for(int b=0;b<n;++b)if(edge[a*n+b]&&at[a]>=at[b])return false;
 }else{
  for(int a=0;a<n;++a)for(int b:succ[a])if(at[a]>=at[b])return false;
 }
 return true;
}

vi build_order(const vi& rk={}){
 vi ord,w(n),due(n);
 vc pl(n,0);
 for(int v=0;v<n;++v)w[v]=int(pred[v].size());
 for(int k=0;k<n;++k){
  fill(due.begin(),due.end(),0);
  for(int v=0;v<n;++v)if(!pl[v])++due[hi[v]];
  int last=n-1;
  for(int b=k,run=0;b<n;++b)if((run+=due[b])==b-k+1){last=b;break;}
  int best=-1;
  for(int v=0;v<n;++v){
   if(pl[v]||w[v]||lo[v]>k||hi[v]>last)continue;
   if(best<0||(rk.empty()?smith(v,best)||(!smith(best,v)&&hi[v]<hi[best]):rk[v]<rk[best]))best=v;
  }
  if(best<0)best=int(find(pl.begin(),pl.end(),0)-pl.begin());
  pl[best]=1,ord.push_back(best);
  for(int u:succ[best])--w[u];
 }
 return ord;
}

constexpr ll INV=1LL<<62;

ll ins_d(const vi& ord,int i,int j){
 int x=ord[i];
 if(j<lo[x]||j>hi[x])return INV;
 ll d=0;
 for(int t=i+1;t<=j;++t){
  int y=ord[t];
  if(edge[x*n+y]||lo[y]>t-1)return INV;
  d+=O[y]*pin[x]-O[x]*pin[y];
 }
 for(int t=i-1;t>=j;--t){
  int y=ord[t];
  if(edge[y*n+x]||hi[y]<t+1)return INV;
  d+=O[x]*pin[y]-O[y]*pin[x];
 }
 return d;
}

ll swp_d(const vi& ord,int i,int j){
 if(i>j)swap(i,j);
 int x=ord[i],y=ord[j];
 if(lo[x]>j||hi[x]<j||lo[y]>i||hi[y]<i||edge[x*n+y])return INV;
 ll so=0,sp=0;
 for(int t=i+1;t<j;++t){
  int z=ord[t];
  if(edge[x*n+z]||edge[z*n+y])return INV;
  so+=O[z],sp+=pin[z];
 }
 return pin[x]*so-O[x]*sp+O[y]*sp-pin[y]*so+O[y]*pin[x]-O[x]*pin[y];
}

vi repair(vi ord,double until){
 if(n<2)return ord;
 mt19937 rng(20261222);
 uniform_real_distribution<double> u(0,1);
 auto draw=[&](int& i,int& j){
  i=int(rng()%n);
  int rc=rng()%8?min(n-1,30):n-1;
  j=i+(rng()%2?1:-1)*(1+int(rng()%rc));
  return j>=0&&j<n;
 };
 double sum=0;int rs=0;
 for(int k=0;k<2000;++k){
  int i,j;if(!draw(i,j))continue;
  ll d=k%2?ins_d(ord,i,j):swp_d(ord,i,j);
  if(d!=INV&&d>0)sum+=double(d),++rs;
 }
 double th=rs?sum/rs:1,tl=th*1e-6,st=elapsed(),tmp=th;
 ll c=cost_of(ord),bc=c;vi best=ord;
 for(ll it=0;;++it){
  if(!(it&255)){
   double nw=elapsed();if(nw>=until||bc<=B)break;
   tmp=th*pow(tl/th,(nw-st)/max(until-st,1e-3));
  }
  int i,j;if(!draw(i,j))continue;
  bool ins=rng()%2;
  ll d=ins?ins_d(ord,i,j):swp_d(ord,i,j);
  if(d==INV||(d>0&&u(rng)>=exp(-double(d)/tmp)))continue;
  if(ins){
   if(i<j)rotate(ord.begin()+i,ord.begin()+i+1,ord.begin()+j+1);
   else rotate(ord.begin()+j,ord.begin()+i,ord.begin()+i+1);
  }else swap(ord[i],ord[j]);
  if((c+=d)<bc)bc=c,best=ord;
 }
 return best;
}

void build_arc_ok(){
 arc_ok.assign(size_t(n)*n,0),arc_ok_b.assign(size_t(n)*n,0);
 for(int a=0;a<n;++a)for(int b=0;b<n;++b)
  arc_ok_b[b*n+a]=arc_ok[a*n+b]=a!=b&&!has(rset,b,a)&&!has(fset,a,b)&&max(lo[a],lo[b]-1)<=min(hi[a],hi[b]-1);
}

static vector<int> cs_off,cs_adj,cp_off,cp_adj;
inline void build_csr(){
 cs_off.assign(n+1,0);cp_off.assign(n+1,0);
 for(int a=0;a<n;++a)cs_off[a+1]=cs_off[a]+int(succ[a].size()),cp_off[a+1]=cp_off[a]+int(pred[a].size());
 cs_adj.resize(cs_off[n]);cp_adj.resize(cp_off[n]);
 for(int a=0;a<n;++a){copy(succ[a].begin(),succ[a].end(),cs_adj.begin()+cs_off[a]);copy(pred[a].begin(),pred[a].end(),cp_adj.begin()+cp_off[a]);}
}
void reduce_edges(){
 words=(n+63)/64;
 vi w(n),tp;
 for(int v=0;v<n;++v)if(!(w[v]=int(pred[v].size())))tp.push_back(v);
 for(size_t k=0;k<tp.size();++k)for(int v:succ[tp[k]])if(!--w[v])tp.push_back(v);
 rset.assign(size_t(n)*words,0),fset.assign(size_t(n)*words,0);
 for(auto it=tp.rbegin();it!=tp.rend();++it){
  int u=*it;
  u64* me=&rset[size_t(u)*words];u64* by=&fset[size_t(u)*words];
  for(int v:succ[u])for(int z=0;z<words;++z)by[z]|=rset[size_t(v)*words+z];
  vi dir;
  for(int v:succ[u])if(!has(fset,u,v))dir.push_back(v);
  for(int z=0;z<words;++z)me[z]=by[z];
  for(int v:succ[u])me[v>>6]|=1ULL<<(v&63);
  succ[u]=std::move(dir);
 }
 for(int v=0;v<n;++v)pred[v].clear();
 for(int u=0;u<n;++u)for(int v:succ[u])pred[v].push_back(u);
 build_arc_ok();
 build_csr();
}

void rotb(vi& ord,int i,int j,int k){
 int* p=ord.data();int kp[MAX_RUN];
 if(j-i<MAX_RUN){copy(p+i,p+j+1,kp);copy(p+j+1,p+k+1,p+i);copy(kp,kp+(j-i+1),p+i+(k-j));}
 else if(k-j<=MAX_RUN){copy(p+j+1,p+k+1,kp);copy_backward(p+i,p+j+1,p+k+1);copy(kp,kp+(k-j),p+i);}
 else rotate(p+i,p+j+1,p+k+1);
}

struct State{
 vi ord,pos;vl po,pp;vector<uint32_t> esr;
 vector<u64> slo[MAX_RUN],shi[MAX_RUN];
 u64 alo[MAX_RUN]={},ahi[MAX_RUN]={};
 ll G=0,E=0,C=0;
 void build(const vi& o){
  ord=o,pos.assign(n,0),po.assign(n+1,0),pp.assign(n+1,0),esr.assign(n,0);
  for(int s=0;s<MAX_RUN;++s)slo[s].assign(n/64+1,0),shi[s].assign(n/64+1,0),alo[s]=ahi[s]=0;
  G=E=0,C=cost_of(o);
  for(int k=0;k+1<n;++k){uint32_t u=SR[size_t(o[k])*n+o[k+1]];esr[k]=u,G+=u&0x1FFFF,E+=u>>17;}
  refresh(0,n-1);
 }
 void refresh(int f,int t){
  const int* o=ord.data();int* ps=pos.data();ll* po0=po.data();ll* pp0=pp.data();
  for(int w=f>>6;w<=t>>6;++w){
   int a0=max(f,w*64),a1=min(t,w*64+63);
   u64 l0=0,l1=0,l2=0,h0=0,h1=0,h2=0;
   for(int k=a0;k<=a1;++k){
    int a=o[k],bl=k-lo[a],ab=hi[a]-k;u64 bt=1ULL<<(k&63);
    ps[a]=k,po0[k+1]=po0[k]+O[a],pp0[k+1]=pp0[k]+pin[a];
    if(bl<=2){l2|=bt;if(bl<=1){l1|=bt;if(bl<=0)l0|=bt;}}
    if(ab<=2){h2|=bt;if(ab<=1){h1|=bt;if(ab<=0)h0|=bt;}}
   }
   u64 sp=~0ULL>>(63-(a1-a0))<<(a0&63),wm=1ULL<<w;
   u64 lw[3]={l0,l1,l2},hw[3]={h0,h1,h2};
   for(int s=0;s<MAX_RUN;++s){
    slo[s][w]=(slo[s][w]&~sp)|lw[s],shi[s][w]=(shi[s][w]&~sp)|hw[s];
    alo[s]=(alo[s]&~wm)|(slo[s][w]?wm:0);
    ahi[s]=(ahi[s]&~wm)|(shi[s][w]?wm:0);
   }
  }
  int e0=max(0,f-1),e1=min(n-2,t);
  for(int k=e0;k<=e1;++k)esr[k]=SR[size_t(o[k])*n+o[k+1]];
 }
 int nxt(const vector<u64>& bits,u64 any,int f)const{
  if(f>=n)return n;
  int w=f>>6;u64 b=bits[w]>>(f&63)<<(f&63),lt=any&(~1ULL<<w);
  return b?w*64+ctz(b):lt?ctz(lt)*64+ctz(bits[ctz(lt)]):n;
 }
 int prv(const vector<u64>& bits,u64 any,int f)const{
  if(f<0)return -1;
  int w=f>>6;u64 b=bits[w]<<(63-(f&63))>>(63-(f&63)),er=any&((1ULL<<w)-1);
  if(b)return w*64+63-clz(b);
  if(!er)return -1;
  int v=63-clz(er);return v*64+63-clz(bits[v]);
 }
};

struct Delta{ll g,e,c;};

inline bool swb_ok(const State& s,int i,int j,int L){
 if(i<0||L<1||i+L>j||j+L>n)return false;
 const int* o=s.ord.data();const int* ps=s.pos.data();
 for(int t=0;t<L;++t)if(j+t>hi[o[i+t]]||i+t<lo[o[j+t]])return false;
 for(int t=0;t<L;++t){int x=o[i+t],ea=cs_off[x],eb=cs_off[x+1];for(int q=ea;q<eb;++q){int hp=ps[cs_adj[q]];if(hp>=i+L&&hp<j+L)return false;}}
 for(int t=0;t<L;++t){int x=o[j+t],ea=cp_off[x],eb=cp_off[x+1];for(int q=ea;q<eb;++q){int hp=ps[cp_adj[q]];if(hp>=i&&hp<j)return false;}}
 return true;
}
inline ll swb_c(const State& s,int i,int j,int L){
 ll xo=s.po[i+L]-s.po[i],xp=s.pp[i+L]-s.pp[i],yo=s.po[j+L]-s.po[j],yp=s.pp[j+L]-s.pp[j];
 ll mo=s.po[j]-s.po[i+L],mp=s.pp[j]-s.pp[i+L];
 return (xp-yp)*mo+(yo-xo)*mp+yo*xp-xo*yp;
}
inline Delta swb_d(const State& s,int i,int j,int L,ll c){
 const int* o=s.ord.data();const uint32_t* sr=SR.data();const uint32_t* er=s.esr.data();
 int x0=o[i],x1=o[i+L-1],y0=o[j],y1=o[j+L-1];ll g=0,e=0;
 auto ad=[&](uint32_t u){g+=ll(u&0x1FFFF),e+=ll(u>>17);};
 auto sb=[&](uint32_t u){g-=ll(u&0x1FFFF),e-=ll(u>>17);};
 if(i>0)sb(er[i-1]),ad(sr[size_t(o[i-1])*n+y0]);
 if(j+L<n)sb(er[j+L-1]),ad(sr[size_t(x1)*n+o[j+L]]);
 if(j==i+L)sb(er[i+L-1]),ad(sr[size_t(y1)*n+x0]);
 else sb(er[i+L-1]),ad(sr[size_t(y1)*n+o[i+L]]),sb(er[j-1]),ad(sr[size_t(o[j-1])*n+x0]);
 return {g,e,c};
}
inline bool sw_ok(const State& s,int i,int j){
 if(i<0||i>=j||j>=n)return false;
 const int* o=s.ord.data();int x=o[i],y=o[j];
 if(j>hi[x]||i<lo[y])return false;
 const int* ps=s.pos.data();
 for(int q=cs_off[x],eb=cs_off[x+1];q<eb;++q)if(ps[cs_adj[q]]<=j)return false;
 for(int q=cp_off[y],eb=cp_off[y+1];q<eb;++q)if(ps[cp_adj[q]]>=i)return false;
 return true;
}
inline ll sw_c(const State& s,int i,int j){return swb_c(s,i,j,1);}
inline Delta sw_d(const State& s,int i,int j,ll c){return swb_d(s,i,j,1,c);}
inline Delta sw_d(const State& s,int i,int j){return swb_d(s,i,j,1,swb_c(s,i,j,1));}

inline ll bk_c(const State& s,int i,int j,int k){
 ll xo=s.po[j+1]-s.po[i],xp=s.pp[j+1]-s.pp[i],yo=s.po[k+1]-s.po[j+1],yp=s.pp[k+1]-s.pp[j+1];
 return xp*yo-xo*yp;
}
inline Delta bk_d(const State& s,int i,int j,int k,ll c){
 const int* o=s.ord.data();const uint32_t* sr=SR.data();const uint32_t* er=s.esr.data();
 int x0=o[i],x1=o[j],y0=o[j+1],y1=o[k];
 uint32_t u1=sr[size_t(y1)*n+x0],v1=er[j];
 ll g=ll(u1&0x1FFFF)-ll(v1&0x1FFFF),e=ll(u1>>17)-ll(v1>>17);
 if(i>0){uint32_t u=sr[size_t(o[i-1])*n+y0],v=er[i-1];g+=ll(u&0x1FFFF)-ll(v&0x1FFFF),e+=ll(u>>17)-ll(v>>17);}
 if(k+1<n){uint32_t u=sr[size_t(x1)*n+o[k+1]],v=er[k];g+=ll(u&0x1FFFF)-ll(v&0x1FFFF),e+=ll(u>>17)-ll(v>>17);}
 return {g,e,c};
}
inline Delta bk_d(const State& s,int i,int j,int k){return bk_d(s,i,j,k,bk_c(s,i,j,k));}
inline bool any_bit(const u64* b,int l,int r){
 int wl=l>>6,wr=r>>6;u64 ml=~0ULL<<(l&63),mr=~0ULL>>(63-(r&63));
 if(wl==wr)return (b[wl]&ml&mr)!=0;
 if((b[wl]&ml)||(b[wr]&mr))return true;
 for(int w=wl+1;w<wr;++w)if(b[w])return true;
 return false;
}
inline bool bk_bits(const State& s,int i,int j,int k){
 int lx=j-i+1,ly=k-j;
 return !(ly<=MAX_RUN&&any_bit(s.shi[ly-1].data(),i,j))&&!(lx<=MAX_RUN&&any_bit(s.slo[lx-1].data(),j+1,k));
}
inline bool bk_dag_ok(const State& s,int i,int j,int k){
 int lx=j-i+1,ly=k-j;const int* o=s.ord.data();
 if(!all_full){
  if(ly>MAX_RUN)for(int t=i;t<=j;++t)if(t+ly>hi[o[t]])return false;
  if(lx>MAX_RUN)for(int t=j+1;t<=k;++t)if(t-lx<lo[o[t]])return false;
 }
 const int* ps=s.pos.data();
 if(lx<=ly){for(int t=i;t<=j;++t){int x=o[t],ea=cs_off[x],eb=cs_off[x+1];for(int q=ea;q<eb;++q){int hp=ps[cs_adj[q]];if(hp>j&&hp<=k)return false;}}}
 else{for(int t=j+1;t<=k;++t){int x=o[t],ea=cp_off[x],eb=cp_off[x+1];for(int q=ea;q<eb;++q){int hp=ps[cp_adj[q]];if(hp>=i&&hp<=j)return false;}}}
 return true;
}
bool bk_ok(const State& s,int i,int j,int k){
 return (all_full||bk_bits(s,i,j,k))&&bk_dag_ok(s,i,j,k);
}

struct Placement{int pos=-1;ll c=0,g=0,e=0;};

inline int prv_hi_lim(const State& s,int from,int stop,int sh){
 if(sh<=MAX_RUN)return max(stop,s.prv(s.shi[sh-1],s.ahi[sh-1],from)+1);
 for(int t=from;t>=stop;--t)if(t+sh>hi[s.ord[t]])return t+1;
 return stop;
}
inline int nxt_lo_lim(const State& s,int from,int stop,int sh,int gap){
 if(sh<=MAX_RUN)return min(stop,s.nxt(s.slo[sh-1],s.alo[sh-1],from)-gap);
 int lim=min(n,stop+gap);
 for(int t=from;t<lim;++t)if(t-sh<lo[s.ord[t]])return t-gap;
 return stop;
}

Placement fit_uneq(const State& s,int hole,int hlen,int src,int slen,int low,int high,double iq,double ib){
 const int* o=s.ord.data();
 int dL=hole>src?hlen-slen:0;
 if(hole<src){
  low=prv_hi_lim(s,hole-1,low,slen);
  high=nxt_lo_lim(s,hole+hlen,high,hlen,hlen);
 }else{
  low=prv_hi_lim(s,hole-1,low,hlen);
  high=nxt_lo_lim(s,hole+hlen,high,slen,hlen);
 }
 if(low>high)return {};
 for(int t=0;t<slen;++t){
  int x=o[src+t];
  low=max(low,lo[x]-dL-t),high=min(high,hi[x]-dL-t);
  if(low>high)return {};
  if(hole<src){
   for(int a:pred[x]){
    int h=s.pos[a];
    if(h>=src)continue;
    if(h>=hole&&h<hole+hlen)return {};
    low=max(low,h+1-(h>=hole?hlen:0));
   }
  }else{
   for(int a:succ[x]){
    int h=s.pos[a];
    if(h<src+slen)continue;
    if(h>=hole&&h<hole+hlen)return {};
    high=min(high,h-(h>=hole?hlen:0));
   }
  }
  if(low>high)return {};
 }
 ll ol=s.po[src+slen]-s.po[src],pl=s.pp[src+slen]-s.pp[src];
 int sf=o[src],sl=o[src+slen-1],hf=o[hole],hl=o[hole+hlen-1];
 ll og=0,oe=0;
 if(hole>0)og+=sv(o[hole-1]*n+hf),oe+=rv(o[hole-1]*n+hf);
 if(hole+hlen<n)og+=sv(hl*n+o[hole+hlen]),oe+=rv(hl*n+o[hole+hlen]);
 if(hole>0&&hole+hlen<n)og-=sv(o[hole-1]*n+o[hole+hlen]),oe-=rv(o[hole-1]*n+o[hole+hlen]);
 ll ph=s.po[hole],pph=s.pp[hole],phh=s.po[hole+hlen],pphh=s.pp[hole+hlen];
 const uint32_t* srf=SR.data()+size_t(sl)*n;
 Placement best;double val=NINF;
 for(int p=low;p<=high;++p){
  int k=p>hole?hlen:0;
  int l=p-1+k,r=p+(p>=hole?hlen:0);
  ll g=0,e=0;
  if(l>=0){uint32_t u=SR[size_t(o[l])*n+sf];g+=u&0x1FFFF,e+=u>>17;}
  if(r<n){uint32_t u=srf[o[r]];g+=u&0x1FFFF,e+=u>>17;}
  if(l>=0&&r<n){uint32_t u=SR[size_t(o[l])*n+o[r]];g-=u&0x1FFFF,e-=u>>17;}
  ll c=(k?(s.po[p+hlen]-phh)*pl-(s.pp[p+hlen]-pphh)*ol:(s.po[p]-ph)*pl-(s.pp[p]-pph)*ol);
  double v=double(g)*iq-2e-6*double(e)-double(c)*ib;
  if(v>val)val=v,best={p,c,g,e};
 }
 if(best.pos>=0)best.g-=og,best.e-=oe;
 return best;
}

bool exchange_uneq(State& s,int i,int j,int l1,int l2,int rad,double iq,double ib,double target){
 if(i<0||l1<1||l2<1||i+l1>=j||j+l2>n)return false;
 int mid=(i+l1+j)/2,dL=l2-l1;
 int la=max(0,i-rad),ha=min(mid-l1,i+rad);
 int lb=max(mid+1,j-rad),hb=min(n-l2,j+rad);
 if(dL>0){
  int u=prv_hi_lim(s,j-1,i+l1,dL);
  if(u>mid+1)return false;
  if(u>i+l1)la=max(la,u-l1);
 }else if(dL<0){
  int v=nxt_lo_lim(s,i+l1,j,-dL,0);
  if(v<=mid)return false;
  if(v<j)hb=min(hb,v);
 }
 if(la>ha||lb>hb)return false;
 Placement a=fit_uneq(s,i,l1,j,l2,la,ha,iq,ib);
 if(a.pos<0)return false;
 Placement b=fit_uneq(s,j,l2,i,l1,lb,hb,iq,ib);
 if(b.pos<0)return false;
 ll xo=s.po[i+l1]-s.po[i],xp=s.pp[i+l1]-s.pp[i];
 ll yo=s.po[j+l2]-s.po[j],yp=s.pp[j+l2]-s.pp[j];
 ll mo=s.po[j]-s.po[i+l1],mp=s.pp[j]-s.pp[i+l1];
 ll swc=(xp-yp)*mo+(yo-xo)*mp+yo*xp-xo*yp;
 ll c=s.C+swc+a.c+b.c,g=s.G+a.g+b.g,e=s.E+a.e+b.e;
 if(c>B||val_of(g,e,c)<target)return false;
 int bx[8],by[8];int* p=s.ord.data();
 int jp=j+dL,p1=a.pos,p2=b.pos+dL;
 if(dL==0){
  for(int t=0;t<l1;++t)swap(p[i+t],p[j+t]);
 }else{
  copy(p+i,p+i+l1,bx);copy(p+j,p+j+l2,by);
  if(dL>0)copy_backward(p+i+l1,p+j,p+jp);
  else copy(p+i+l1,p+j,p+i+l2);
  copy(by,by+l2,p+i);copy(bx,bx+l1,p+jp);
 }
 if(p1<i)rotate(p+p1,p+i,p+i+l2);
 else if(p1>i)rotate(p+i,p+i+l2,p+p1+l2);
 if(p2<jp)rotate(p+p2,p+jp,p+jp+l1);
 else if(p2>jp)rotate(p+jp,p+jp+l1,p+p2+l1);
 s.refresh(min(i,p1),max(j+l2,p2+l1)-1);
 s.C=c,s.G=g,s.E=e;
 return true;
}

bool exchange_blocks(State& s,int i,int j,int len,double iq,double ib,double target){
 return exchange_uneq(s,i,j,len,len,24,iq,ib,target);
}

bool try_xswap(State& s,int a,int b,int L,double ib,double th,double cur,double& no){
 int pa=s.pos[a],pb=s.pos[b],cs[2][2],nc=0;
 if(pb>pa+1){
  if(pa+1+L<=pb&&pb+L<=n)cs[nc][0]=pa+1,cs[nc][1]=pb,++nc;
  if(pa-L+1>=0&&pa+1<=pb-L)cs[nc][0]=pa-L+1,cs[nc][1]=pb-L,++nc;
 }else if(pb<pa){
  if(pb+L<=pa+1&&pa+1+L<=n)cs[nc][0]=pb,cs[nc][1]=pa+1,++nc;
  if(pb-L>=0&&pb<=pa-L+1)cs[nc][0]=pb-L,cs[nc][1]=pa-L+1,++nc;
 }
 double iq=1.0/max(double(Q_SUM+s.G),1e-9);
 for(int q=0;q<nc;++q){
  int si=cs[q][0],sj=cs[q][1];
  if(!swb_ok(s,si,sj,L))continue;
  ll c=swb_c(s,si,sj,L);if(s.C+c>B)continue;
  Delta d=swb_d(s,si,sj,L,c);
  if(double(d.g)*iq-2e-6*double(d.e)-double(d.c)*ib<th)continue;
  double nv=val_of(s.G+d.g,s.E+d.e,s.C+d.c);
  if(nv-cur<th)continue;
  for(int t=0;t<L;++t)swap(s.ord[si+t],s.ord[sj+t]);
  s.refresh(si,sj+L-1),s.G+=d.g,s.E+=d.e,s.C+=d.c,no=nv;
  return true;
 }
 if(weak_links&&!dense_dag&&n>=8&&L>=1&&L<=4){
  int si=min(pa,pb),sj=max(pa,pb);
  if(exchange_uneq(s,si,sj,L,L,12,iq,ib,cur+th)){no=val_of(s.G,s.E,s.C);return true;}
  if(pa<pb&&exchange_uneq(s,pa+1,pb,L,L,12,iq,ib,cur+th)){no=val_of(s.G,s.E,s.C);return true;}
  if(pb<pa&&exchange_uneq(s,pb,pa+1,L,L,12,iq,ib,cur+th)){no=val_of(s.G,s.E,s.C);return true;}
 }
 return false;
}

void run_range(const State& s,int i,int L,int& f,int& l){
 int en=i+L-1;
 f=s.prv(s.shi[L-1],s.ahi[L-1],i-1)+1,l=s.nxt(s.slo[L-1],s.alo[L-1],en+1)-L;
 for(int t=i;t<=en;++t){
  int x=s.ord[t];
  f=max(f,lo[x]-(t-i)),l=min(l,hi[x]-(t-i));
  for(int p:pred[x])if(s.pos[p]<i)f=max(f,s.pos[p]+1);
  for(int u:succ[x])if(s.pos[u]>en)l=min(l,s.pos[u]-L);
 }
}

struct Rng{
 u64 s=0x9E3779B97F4A7C15ULL;
 u64 next(){s^=s<<7;s^=s>>9;return s;}
 int below(int m){return int((next()>>32)*u64(m)>>32);}
};

void build_penalty(){
 pen.assign(size_t(n)*n,0);
 vi br(n),o(n),p(n),ah(n);
 for(int a=0;a<n;++a)br[a]=a;
 stable_sort(br.begin(),br.end(),smith);
 double un=CW/double(B);
 for(int x=0;x<n;++x)o[x]=int(O[br[x]]),p[x]=int(pin[br[x]]);
 for(int x=0;x<n;++x){
  int a=br[x];
  for(int z=x+1;z<n;++z)ah[z]=p[x]*o[z]-o[x]*p[z];
  for(int y=x+1;y<n;++y){
   int b=br[y];ll sm=0;
   for(int z=x+1;z<y;++z)sm+=min(ah[z],p[z]*o[y]-o[z]*p[y]);
   double bt=double(sm);
   pen[a*n+b]=un*bt,pen[b*n+a]=un*(bt+double(pin[a]*O[b]-O[a]*pin[b]));
  }
 }
}

inline bool reachable(const State& s,int a,int b){
 int pa=s.pos[a],pb=s.pos[b];
 return ((pb>pa)&((slo[b]<=pa+1)|(shi[a]>=pb-1)))|((pb<pa)&((shi[b]>=pa)|(slo[a]<=pb)));
}

void build_lists_pos(const State& s,bool um){
 double gw=1.0/max(double(Q_SUM+s.G),1e-9),un=weight/double(B);
 av.resize(size_t(n)*n);
 static vd left,right,nv,pv;
 if(int(left.size())<n)left.resize(n),right.resize(n);
 if(weak_links){
  fill(left.begin(),left.begin()+n,0.0);
  fill(right.begin(),right.begin()+n,0.0);
  for(int j=0;j+1<n;++j){
   int a=s.ord[j],b=s.ord[j+1];uint32_t u=s.esr[j];
   right[a]=left[b]=double(u&0x1FFFF)*gw-2e-6*double(u>>17);
  }
 }
 outb.assign(n,NINF),inb.assign(n,NINF);
 nof.assign(size_t(n)*LS,0),pof.assign(size_t(n)*LS,0);
 ncnt.assign(n,0),pcnt.assign(n,0),slo.resize(n),shi.resize(n);
 nv.assign(size_t(n)*LS,NINF),pv.assign(size_t(n)*LS,NINF);
 for(int x=0;rlist&&x<n;++x)run_range(s,s.pos[x],1,slo[x],shi[x]);
 const int* pos=s.pos.data();const ll* po=s.po.data();const ll* pp=s.pp.data();
 const uint32_t* sr=SR.data();const double* p0=pen.data();
 auto* avd=av.data();double* ob=outb.data();double* ib0=inb.data();
 int* no=nof.data();int* po0=pof.data();int* nc=ncnt.data();int* pc=pcnt.data();
 double* nvd=nv.data();double* pvd=pv.data();
 const double* lfd=left.data();const double* rgd=right.data();
 const int ls=LS;const bool wl=weak_links,rl=rlist;
 auto ins=[&](int* id,double* vl,int& cn,int x,double v){
  if(cn==ls&&v<=vl[ls-1])return;
  int p=cn<ls?cn++:ls-1;
  while(p>0&&v>vl[p-1])vl[p]=vl[p-1],id[p]=id[p-1],--p;
  vl[p]=v,id[p]=x;
 };
 for(int a=0;a<n;++a){
  int pa=pos[a],la=lo[a],ha=hi[a];
  ll oa=O[a],pya=pin[a],opa=po[pa],opa1=po[pa+1],ppa=pp[pa],ppa1=pp[pa+1];
  const char* okr=arc_ok.data()+size_t(a)*n;
  const uint32_t* srr=sr+size_t(a)*n;const double* pr=p0+size_t(a)*n;
  auto* avr=avd+size_t(a)*n;
  double ra=wl?0.52*rgd[a]:0.0,boa=NINF;
  int* noa=no+size_t(a)*ls;double* nva=nvd+size_t(a)*ls;int cna=0;
  for(int b=0;b<n;++b){
   if(!okr[b])continue;
   int pb=pos[b];double pn;
   if(pb==pa+1)pn=0.0;
   else if(pb>pa+1){
    bool o1=lo[b]<=pa+1&&pa+1<=hi[b],o2=la<=pb-1&&pb-1<=ha;
    if(o1||o2){
     ll yo=po[pb]-opa1,yp=pp[pb]-ppa1,bc=INV;
     if(o1)bc=min(bc,yp*O[b]-yo*pin[b]);
     if(o2)bc=min(bc,pya*yo-oa*yp);
     double ppn=un*max(0.0,double(bc));pn=um?min(weight*pr[b],ppn):ppn;
    }else pn=weight*pr[b];
   }else{
    bool o1=lo[b]<=pa&&pa<=hi[b]&&la<=pa-1&&pa-1<=ha,o2=la<=pb&&pb<=ha&&lo[b]<=pb+1&&pb+1<=hi[b];
    if(o1||o2){
     ll bc=INV;
     if(o1)bc=min(bc,pin[b]*(opa1-po[pb+1])-O[b]*(ppa1-pp[pb+1]));
     if(o2)bc=min(bc,(ppa-pp[pb])*oa-(opa-po[pb])*pya);
     double ppn=un*max(0.0,double(bc));pn=um?min(weight*pr[b],ppn):ppn;
    }else pn=weight*pr[b];
   }
   uint32_t u=srr[b];double v=double(u&0x1FFFF)*gw-2e-6*double(u>>17)-pn;
   avr[b]=float(v);
   if(v>boa)boa=v;
   if(v>ib0[b])ib0[b]=v;
   if(!rl||reachable(s,a,b)){
    double va=wl?v-0.52*lfd[b]:v;
    if(cna<ls||va>nva[ls-1]){
     int p=cna<ls?cna++:ls-1;
     while(p>0&&va>nva[p-1])nva[p]=nva[p-1],noa[p]=noa[p-1],--p;
     nva[p]=va,noa[p]=b;
    }
    double vb=wl?v-ra:v;
    ins(po0+size_t(b)*ls,pvd+size_t(b)*ls,pc[b],a,vb);
   }
  }
  ob[a]=boa,nc[a]=cna;
 }
 for(int a=0;a<n;++a){if(ob[a]<-1e299)ob[a]=0;if(ib0[a]<-1e299)ib0[a]=0;}
}

bool drag_ch(const State& s,int i,int j,Delta& d){
 const int* o=s.ord.data();
 int x=o[i],a=min(i,j),b=max(i,j),L=b-a+1;bool fw=j>i;
 char* in=din.data();ll on=0,pn=0,od=0,pd=0,cfv=0,cb=0;int cnt=0;
 for(int q=a;q<=b;++q){
  int y=o[q];bool mn=y==x||(fw?has(rset,x,y):has(rset,y,x));in[q-a]=mn;
  if(mn)cb+=O[y]*pn-pin[y]*on,od+=O[y],pd+=pin[y],++cnt;
  else cfv+=O[y]*pd-pin[y]*od,on+=O[y],pn+=pin[y];
 }
 int* sg=dseg.data();int t=0;
 for(int q=a;q<=b;++q)if(in[q-a]!=fw)sg[t++]=o[q];
 for(int q=a;q<=b;++q)if(in[q-a]==fw)sg[t++]=o[q];
 ll g=0,e=0;auto ar=[&](int u,int v,int z){g+=z*sv(u*n+v),e+=z*rv(u*n+v);};
 for(int q=a;q<b;++q)if(in[q-a]!=in[q+1-a])ar(o[q],o[q+1],-1);
 for(t=0;t+1<L;++t)if(s.pos[sg[t+1]]!=s.pos[sg[t]]+1)ar(sg[t],sg[t+1],1);
 if(a>0)ar(o[a-1],o[a],-1),ar(o[a-1],sg[0],1);
 if(b+1<n)ar(o[b],o[b+1],-1),ar(sg[L-1],o[b+1],1);
 d={g,e,fw?cfv:cb};
 bool ok=cnt<L;
 for(t=0;ok&&!all_full&&t<L;++t)ok=lo[sg[t]]<=a+t&&a+t<=hi[sg[t]];
 return ok;
}

int drag_best(const State& s,int i,bool fw,double iq,double ib,Delta& best){
 const int* o=s.ord.data();int x=o[i],wl=fw?n:-1;
 if(fw)for(int u:succ[x])wl=min(wl,s.pos[u]);
 else for(int u:pred[x])wl=max(wl,s.pos[u]);
 int lim=fw?min(n-1,i+DR):max(0,i-DR);
 if(fw?wl>=lim:wl<=lim)return -1;
 int stp=fw?1:-1,ou=i-stp>=0&&i-stp<n?o[i-stp]:-1;
 auto sof=[&](int u,int v){return fw?SR[u*n+v]:SR[v*n+u];};
 ll gn=0,en=0,go=0,eo=0,c=0,od=O[x],pd=pin[x];
 int ed=x,nn=-1,fn=-1,cn=0,cd=1,rm=all_full?n:fw?hi[x]-i:i-lo[x],bj=-1;
 double br=NINF;
 for(int j=i+stp;j!=lim+stp;j+=stp){
  int y=o[j];uint32_t ws=sof(o[j-stp],y);go+=ws&0x1FFFF,eo+=ws>>17;
  if(fw?has(rset,x,y):has(rset,y,x)){
   uint32_t a=sof(ed,y);gn+=a&0x1FFFF,en+=a>>17;
   ed=y,++cd,od+=O[y],pd+=pin[y];
   if(!all_full)rm=min(rm,(fw?hi[y]-j:j-lo[y])+cn);
  }else{
   if(fn>=0){uint32_t a=sof(fn,y);gn+=a&0x1FFFF,en+=a>>17;}else nn=y;
   fn=y,++cn,c+=fw?O[y]*pd-pin[y]*od:pin[y]*od-O[y]*pd;
   if(!all_full&&(fw?j-cd<lo[y]:j+cd>hi[y]))break;
  }
  if(cn>rm)break;
  if((fw?j<=wl:j>=wl)||!cn||s.C+c>B)continue;
  int nx=j+stp>=0&&j+stp<n?o[j+stp]:-1;
  ll g=gn-go,e=en-eo;uint32_t jn=sof(fn,x);g+=jn&0x1FFFF,e+=jn>>17;
  if(ou>=0){uint32_t a=sof(ou,nn),b=sof(ou,x);g+=ll(a&0x1FFFF)-ll(b&0x1FFFF),e+=ll(a>>17)-ll(b>>17);}
  if(nx>=0){uint32_t a=sof(ed,nx),b=sof(y,nx);g+=ll(a&0x1FFFF)-ll(b&0x1FFFF),e+=ll(a>>17)-ll(b>>17);}
  double rk=double(g)*iq-2e-6*double(e)-double(c)*ib;
  if(rk>br)br=rk,bj=j,best={g,e,c};
 }
 return bj;
}

static vector<uint32_t> kp_pst;static uint32_t kp_gen=0;
struct Move{int i,j,k;double rk;Delta d;};
inline double regret(int a,int b){return max(outb[a],inb[b])-double(av[a*n+b]);}

bool best_mv(const State& s,int t,double ib,const vector<pair<int,int>>& kp,Move& bm){
 const int* o=s.ord.data();const int* ps=s.pos.data();int u=o[t],v=o[t+1];
 double iq=1.0/max(double(Q_SUM+s.G),1e-9);bm.rk=NINF;
 if(int(kp_pst.size())<n)kp_pst.assign(n,0);
 if(!++kp_gen){fill(kp_pst.begin(),kp_pst.end(),0);kp_gen=1;}
 for(auto& a:kp){int p=ps[a.first];if(p+1<n&&o[p+1]==a.second)kp_pst[p]=kp_gen;}
 kp_pst[t]=0;
 auto kept=[&](int at){return at>=0&&kp_pst[at]==kp_gen;};
 const char* aok=arc_ok.data();
 const uint32_t* sr=SR.data();const uint32_t* esr=s.esr.data();
 const auto* avd=av.data();const double* ob=outb.data();const double* ib0=inb.data();
 auto go=[&](int i,int j,int k){
  if(i<0||j<i||k<=j||k>=n)return;
  if(kept(i-1)||kept(j)||kept(k))return;
  if(!all_full&&!bk_bits(s,i,j,k))return;
  int x0=o[i],x1=o[j],y0=o[j+1],y1=o[k];
  int e1=y1*n+x0,e2=0,e3=0;
  if(!aok[e1])return;
  if(i>0){e2=o[i-1]*n+y0;if(!aok[e2])return;}
  if(k+1<n){e3=x1*n+o[k+1];if(!aok[e3])return;}
  ll c=bk_c(s,i,j,k);if(s.C+c>B)return;
  uint32_t u1=sr[e1],v1=esr[j];
  ll g=ll(u1&0x1FFFF)-ll(v1&0x1FFFF),e=ll(u1>>17)-ll(v1>>17);
  double ws=max(ob[y1],ib0[x0])-double(avd[e1]);
  if(i>0){
   uint32_t u=sr[e2],v=esr[i-1];g+=ll(u&0x1FFFF)-ll(v&0x1FFFF),e+=ll(u>>17)-ll(v>>17);
   double r=max(ob[o[i-1]],ib0[y0])-double(avd[e2]);if(r>ws)ws=r;
  }
  if(k+1<n){
   uint32_t u=sr[e3],v=esr[k];g+=ll(u&0x1FFFF)-ll(v&0x1FFFF),e+=ll(u>>17)-ll(v>>17);
   double r=max(ob[x1],ib0[o[k+1]])-double(avd[e3]);if(r>ws)ws=r;
  }
  double rk=double(g)*iq-2e-6*double(e)-double(c)*ib+ws;
  if(rk<=bm.rk)return;
  if((j>i||k>j+1)&&!bk_dag_ok(s,i,j,k))return;
  bm={i,j,k,rk,{g,e,c}};
 };
 int lm_u=min(ncnt[u],weak_links?6:LS);
 int lm_v=min(pcnt[v],weak_links?6:LS);
 int fu[16],lv[16],nfu=0,nlv=0;
 for(int h=0;h<lm_u;++h)fu[nfu++]=ps[nof[size_t(u)*LS+h]];
 for(int h=0;h<lm_v;++h)lv[nlv++]=ps[pof[size_t(v)*LS+h]];
 auto fw=[&](int x,auto&& f){int lm=min(ncnt[x],weak_links?6:LS);const int* nf=&nof[size_t(x)*LS];for(int h=0;h<lm;++h)f(ps[nf[h]]);};
 auto ld=[&](int x,auto&& f){int lm=min(pcnt[x],weak_links?6:LS);const int* pf=&pof[size_t(x)*LS];for(int h=0;h<lm;++h)f(ps[pf[h]]);};
 for(int h=0;h<nfu;++h){
  int pc=fu[h];
  if(pc>t+1){
   if(kept(pc-1)||!aok[u*n+o[pc]])continue;
   for(int L=1;L<=3;++L)go(t+1,pc-1,pc+L-1);
   for(int g=0;g<nlv;++g){int k=lv[g];if(k>=pc)go(t+1,pc-1,k);}
   fw(o[pc-1],[&](int q){if(q-1>=pc)go(t+1,pc-1,q-1);});
   if(weak_links){
    for(int L=1;L<=3;++L)go(t-L+1,t,pc-1);
    for(int g=0;g<nlv;++g){int p=lv[g];if(p+1<=t)go(p+1,t,pc-1);}
    fw(o[pc-1],[&](int q){if(q<=t)go(q,t,pc-1);});
   }
  }else if(pc<t){
   if(kept(pc-1)||!aok[u*n+o[pc]])continue;
   for(int L=1;L<=3;++L)go(pc,pc+L-1,t),go(pc,t-L,t);
   if(pc>0)fw(o[pc-1],[&](int y){if(y-1>=pc&&y-1<t)go(pc,y-1,t);});
   for(int g=0;g<nlv;++g){int j=lv[g];if(j>=pc&&j<t)go(pc,j,t);}
  }
 }
 for(int g=0;g<nlv;++g){
  int pc=lv[g];
  if(pc<t){
   if(kept(pc)||!aok[o[pc]*n+v])continue;
   for(int L=1;L<=3;++L)go(pc-L+1,pc,t);
   ld(o[pc+1],[&](int p){if(p+1<=pc)go(p+1,pc,t);});
   if(weak_links){
    for(int L=1;L<=3;++L)go(pc+1,t,t+L);
    ld(o[pc+1],[&](int p){if(p>t)go(pc+1,t,p);});
   }
  }else if(pc>t+1){
   if(kept(pc)||!aok[o[pc]*n+v])continue;
   for(int L=1;L<=3;++L)go(t+1,t+L,pc),go(t+1,pc-L,pc);
   if(pc+1<n)ld(o[pc+1],[&](int j){if(j>=t+1&&j<pc)go(t+1,j,pc);});
  }
 }
 if(sw_in_ch){
  auto go_sw=[&](int p,int q){
   if(p==q)return;
   if(p>q)swap(p,q);
   if(p<0||q>=n||q==p+1)return;
   if(kept(p-1)||kept(p)||kept(q-1)||kept(q))return;
   int x=o[p],y=o[q];
   if((p>0&&!aok[o[p-1]*n+y])||!aok[y*n+o[p+1]]||!aok[o[q-1]*n+x]||(q+1<n&&!aok[x*n+o[q+1]]))return;
   if(lo[y]>p||hi[y]<p||lo[x]>q||hi[x]<q)return;
   ll c=sw_c(s,p,q);if(s.C+c>B)return;
   Delta d=sw_d(s,p,q,c);
   double ws=max(regret(y,o[p+1]),regret(o[q-1],x));
   if(p>0)ws=max(ws,regret(o[p-1],y));
   if(q+1<n)ws=max(ws,regret(x,o[q+1]));
   double rk=double(d.g)*iq-2e-6*double(d.e)-double(d.c)*ib+ws;
   if(rk<=bm.rk||!sw_ok(s,p,q))return;
   bm={p,-1,q,rk,d};
  };
  for(int h=0;h<nfu;++h)go_sw(t+1,fu[h]);
  for(int g=0;g<nlv;++g)go_sw(t,lv[g]);
  if(!dense_dag){
   auto g2=[&](int p,int q){
    if(p>q)swap(p,q);
    if(p<0||p+2>q||q+2>n||kept(p-1)||kept(p+1)||kept(q-1)||kept(q+1))return;
    int x0=o[p],x1=o[p+1],y0=o[q],y1=o[q+1];
    if(lo[y0]>p||hi[y0]<p||lo[y1]>p+1||hi[y1]<p+1||lo[x0]>q||hi[x0]<q||lo[x1]>q+1||hi[x1]<q+1)return;
    if((p>0&&!aok[o[p-1]*n+y0])||(q+2<n&&!aok[x1*n+o[q+2]]))return;
    if(q==p+2?!aok[y1*n+x0]:(!aok[y1*n+o[p+2]]||!aok[o[q-1]*n+x0]))return;
    ll c=swb_c(s,p,q,2);if(s.C+c>B)return;
    Delta d=swb_d(s,p,q,2,c);
    double ws=q==p+2?regret(y1,x0):max(regret(y1,o[p+2]),regret(o[q-1],x0));
    if(p>0)ws=max(ws,regret(o[p-1],y0));
    if(q+2<n)ws=max(ws,regret(x1,o[q+2]));
    double rk=double(d.g)*iq-2e-6*double(d.e)-double(d.c)*ib+ws;
    if(rk<=bm.rk||!swb_ok(s,p,q,2))return;
    bm={p,-2,q+1,rk,d};
   };
   for(int h=0;h<nfu;++h)g2(t+1,fu[h]),g2(t-1,fu[h]-2);
   for(int g=0;g<nlv;++g)g2(t-1,lv[g]-1),g2(t+1,lv[g]+1);
  }
 }
 return bm.rk>-1e299;
}

bool chain_mv(State& s,int t,double tgt,double ib){
 static vector<Move> dn;static vector<pair<int,int>> kp;dn.clear(),kp.clear();
 int lim_cd=weak_links?24:CD;
 int blen=0,ext=0;double bnw=NINF;
 for(int dp=0;dp<lim_cd;++dp){
  Move m;if(!best_mv(s,t,ib,kp,m))break;
  if(m.j<0){int L=-m.j;for(int q=0;q<L;++q)swap(s.ord[m.i+q],s.ord[m.k-L+1+q]);}else rotb(s.ord,m.i,m.j,m.k);
  s.refresh(m.i,m.k);s.G+=m.d.g,s.E+=m.d.e,s.C+=m.d.c;dn.push_back(m);
  double nw=val_of(s.G,s.E,s.C);
  if(nw>=tgt){
   if(nw>bnw)bnw=nw,blen=int(dn.size()),ext=0;
   else if(++ext>=2)break;
  }else if(blen)break;
  int pl[4],np=0;
  if(m.j<0){int L=-m.j;pl[np++]=m.i-1,pl[np++]=m.i+L-1,pl[np++]=m.k-L,pl[np++]=m.k;}
  else{pl[np++]=m.i-1,pl[np++]=m.i+(m.k-m.j)-1,pl[np++]=m.k;}
  double ws=-1;
  for(int q=0;q<np;++q){
   int at=pl[q];if(at<0||at+1>=n)continue;
   int a=s.ord[at],b=s.ord[at+1];kp.push_back({a,b});
   double ls=regret(a,b);if(ls>ws)ws=ls,t=at;
  }
  if(!blen&&(ws<0||nw+ws<tgt))break;
  if(ws<0)break;
 }
 int f=n,to=-1;
 for(size_t h=dn.size();h-->size_t(blen);){
  Move& m=dn[h];
  if(m.j<0){int L=-m.j;for(int q=0;q<L;++q)swap(s.ord[m.i+q],s.ord[m.k-L+1+q]);}else rotb(s.ord,m.i,m.i+(m.k-m.j)-1,m.k);
  s.G-=m.d.g,s.E-=m.d.e,s.C-=m.d.c;f=min(f,m.i),to=max(to,m.k);
 }
 if(to>=0)s.refresh(f,to);
 return blen>0;
}

bool places_best(State& s,const int* pl,int k,double ib,double tgt){
 static double f[(1<<MP)*MP],at[MP][MP],lf[MP][MP],rt[MP][MP],py[MP],bs[MP],gp[MP];
 static signed char fr[(1<<MP)*MP];
 static int sn[1<<MP],ft[MP],wn[MP],nd[MP],bt[MP],fs[MP],fn[MP];
 static ll oof[1<<MP],oo[MP+1];static bool jn[MP+1];
 int full=(1<<k)-1;const int* o=s.ord.data();
 double gw=1.0/max(double(Q_SUM+s.G),1e-9);
 auto sc=[&](int a,int b){return gw*double(sv(a*n+b))-2e-6*double(rv(a*n+b));};
 auto ch=[&](int a){return binary_search(pl,pl+k,s.pos[a]);};
 oo[0]=0,jn[k]=false;
 for(int j=0;j<k;++j){
  wn[j]=o[pl[j]],oo[j+1]=oo[j]+O[wn[j]],jn[j]=j>0&&pl[j]==pl[j-1]+1;
  bs[j]=double(L0+s.po[pl[j]]-oo[j]),gp[j]=j>0?double(s.pp[pl[j]]-s.pp[pl[j-1]+1])*ib:0;
 }
 for(int x=0;x<k;++x){
  int a=wn[x];nd[x]=0,fs[x]=lo[a],fn[x]=hi[a],py[x]=double(pin[a])*ib;
  for(int u:pred[a])if(!ch(u))fs[x]=max(fs[x],s.pos[u]+1);
  for(int v:succ[a])if(!ch(v))fn[x]=min(fn[x],s.pos[v]-1);
  for(int y=0;y<k;++y){if(edge[wn[y]*n+a])nd[x]|=1<<y;at[x][y]=sc(wn[y],a);}
  for(int j=0;j<k;++j)lf[j][x]=!jn[j]&&pl[j]>0?sc(o[pl[j]-1],a):0,rt[j][x]=!jn[j+1]&&pl[j]+1<n?sc(a,o[pl[j]+1]):0;
 }
 oof[0]=0;
 for(int m=1;m<=full;++m)oof[m]=oof[m&(m-1)]+O[wn[ctz(m)]],sn[m]=0;
 for(int j=0;j<k;++j){ft[j]=0;for(int x=0;x<k;++x)ft[j]|=(fs[x]<=pl[j]&&pl[j]<=fn[x])<<x;}
 for(int x=0;x<k;++x)if(!nd[x]&&(ft[0]>>x&1))f[(1<<x)*k+x]=lf[0][x]-py[x]*bs[0],fr[(1<<x)*k+x]=-1,sn[1<<x]=1<<x;
 int fre=0;for(int x=0;x<k;++x)fre|=!nd[x]<<x;
 for(int m=1;m<full;++m){
  if(!sn[m])continue;
  int j=popc(m),rd=ft[j]&~m,op=rd&fre;
  for(int z=rd&~fre;z;z&=z-1)if(!(nd[ctz(z)]&~m))op|=z&-z;
  if(!op)continue;
  double om=double(oof[m]),sh=gp[j]*(om-double(oo[j]));const double* hr=f+m*k;
  for(int z=op;z;z&=z-1){
   int x=ctz(z);double cg=py[x]*(bs[j]+om);
   auto vl=[&](int l){return hr[l]+(jn[j]?at[x][l]:rt[j-1][l]+lf[j][x])-cg-sh;};
   int ls=sn[m],ag=ctz(ls);double tp=vl(ag);
   for(ls&=ls-1;ls;ls&=ls-1){int l=ctz(ls);double v=vl(l);if(v>tp)tp=v,ag=l;}
   f[(m|1<<x)*k+x]=tp,fr[(m|1<<x)*k+x]=static_cast<signed char>(ag),sn[m|1<<x]|=1<<x;
  }
 }
 int last=-1;
 for(int x=0;x<k;++x)if((sn[full]>>x&1)&&(last<0||f[full*k+x]+rt[k-1][x]>f[full*k+last]+rt[k-1][last]))last=x;
 if(last<0)return false;
 for(int m=full,j=k-1;j>=0;--j){int pv=fr[m*k+last];bt[j]=wn[last],m^=1<<last,last=pv;}
 if(equal(bt,bt+k,wn))return false;
 ll g=0,e=0,c=0,no=0;
 auto chg=[&](int a,int b,int sg){g+=sg*sv(a*n+b),e+=sg*rv(a*n+b);};
 for(int j=0;j<k;++j){
  int p=pl[j];
  if(jn[j])chg(wn[j-1],wn[j],-1),chg(bt[j-1],bt[j],1);
  else if(p>0)chg(o[p-1],wn[j],-1),chg(o[p-1],bt[j],1);
  if(!jn[j+1]&&p+1<n)chg(wn[j],o[p+1],-1),chg(bt[j],o[p+1],1);
  if(j>0)c+=(s.pp[p]-s.pp[pl[j-1]+1])*(no-oo[j]);
  ll fb=L0+s.po[p]-oo[j];
  c+=pin[bt[j]]*(fb+no)-pin[wn[j]]*(fb+oo[j]),no+=O[bt[j]];
 }
 if(s.C+c>B||val_of(s.G+g,s.E+e,s.C+c)<tgt)return false;
 for(int j=0;j<k;++j)s.ord[pl[j]]=bt[j];
 s.refresh(pl[0],pl[k-1]),s.G+=g,s.E+=e,s.C+=c;
 return true;
}

bool pair_mv(State& s,u64 r,double ib,double tgt){
 int x=int((r>>32)*u64(n)>>32);bool fl=r&1;
 int cn=fl?ncnt[x]:pcnt[x];if(!cn)return false;
 int c=(fl?nof:pof)[size_t(x)*LS+int((r>>1&255)*cn>>8)],px=s.pos[x],pc=s.pos[c];
 if(pc==(fl?px+1:px-1))return false;
 int pl[2*MP],k=0;
 if(all_full){
  for(int d=0;d<PS;++d)pl[k++]=px-1+d,pl[k++]=fl?pc-d:pc+d;
  sort(pl,pl+k);k=int(unique(pl,pl+k)-pl);
  int f=0;while(f<k&&pl[f]<0)++f;while(k>f&&pl[k-1]>=n)--k;
  return k-f>=2&&places_best(s,pl+f,k-f,ib,tgt);
 }
 auto col=[&](int ct){
  int gt=0;if(lo[s.ord[ct]]<hi[s.ord[ct]])pl[k++]=ct,++gt;
  for(int d=1;d<n&&gt<PS&&k<2*MP;++d){
   int l=ct-d,ri=ct+d;
   if(l>=0&&lo[s.ord[l]]<hi[s.ord[l]]){pl[k++]=l,++gt;if(gt>=PS||k>=2*MP)break;}
   if(ri<n&&lo[s.ord[ri]]<hi[s.ord[ri]])pl[k++]=ri,++gt;
   if(l<0&&ri>=n)break;
  }
 };
 col(px),col(pc);sort(pl,pl+k);k=int(unique(pl,pl+k)-pl);
 return k>=2&&places_best(s,pl,k,ib,tgt);
}

struct BMask{
 u64 w[8]={};
 bool has(int b)const{return (w[b>>6]>>(b&63))&1;}
 void set(int b){w[b>>6]|=1ULL<<(b&63);}
 bool ov(const BMask& o,int nw)const{for(int i=0;i<nw;++i)if(w[i]&o.w[i])return true;return false;}
 void mg(const BMask& o,int nw){for(int i=0;i<nw;++i)w[i]|=o.w[i];}
};
struct AE{int to;double gt;};
struct BS{double sc;int cur;uint8_t len;int p[MAX_K]={};BMask m;};
struct CC{double est;int len;int nd[MAX_K]={};};
struct RR{bool imp=false;int bb=0;vi ord;double val=NINF;};

struct Vlsn{
 int G=0,nw=0;double lam=0,ib=0;
 vi L,Re,ln,lw,rw,bo;vl Ob,Pa;vd bt,eg;
 vector<vi> mem,ic;vector<vector<AE>> adj;
 inline double aw(int a,int b)const{return a<0||b<0?0.0:lam*double(sv(a*n+b))-2e-6*double(rv(a*n+b));}
 inline double psi(int a)const{int g=bo[a];return ib*(double(O[a])*double(Pa[g])+double(pin[a])*double(Ob[g]));}
 bool part(const State& s,int sm,Rng& rng){
  vc iw(n,0);for(int p=0;p<n;++p)if(lo[s.ord[p]]==hi[s.ord[p]])iw[p]=1;
  for(int sl=0;sl<n;){
   if(iw[sl]){++sl;continue;}
   int sr=sl;while(sr+1<n&&!iw[sr+1])++sr;
   for(int cu=sl;sr-cu+1>sm;){
    int wl=cu+max(1,sm-3),wh=min(sr,cu+sm),bw=wl;double bs=NINF;
    for(int w=wl;w<=wh;++w){
     double sc=aw(s.ord[w-1],s.ord[w])+(w+1<n?aw(s.ord[w],s.ord[w+1]):0)+0.004*double(rng.below(65536))/65536.0;
     if(sc>bs)bs=sc,bw=w;
    }
    iw[bw]=1,cu=bw+1;
   }
   sl=sr+1;
  }
  L.clear(),Re.clear(),ln.clear(),lw.clear(),rw.clear(),Ob.clear(),Pa.clear(),bt.clear(),mem.clear();bo.assign(n,-1);
  for(int p=0;p<n;){
   if(iw[p]){++p;continue;}
   int r=p;while(r+1<n&&!iw[r+1])++r;
   int g=int(L.size()),l0=p?s.ord[p-1]:-1,r0=r+1<n?s.ord[r+1]:-1;
   L.push_back(p),Re.push_back(r),ln.push_back(r-p+1),lw.push_back(l0),rw.push_back(r0);
   Ob.push_back(s.po[p]),Pa.push_back(s.pp[n]-s.pp[r+1]);
   vi m;m.reserve(r-p+1);ll bg=0,be=0,bd=0,os=0;int pv=l0;
   for(int k=p;k<=r;++k){
    int a=s.ord[k];m.push_back(a),bo[a]=g;
    if(pv>=0)bg+=sv(pv*n+a),be+=rv(pv*n+a);
    bd+=os*pin[a],os+=O[a],pv=a;
   }
   if(r0>=0&&pv>=0)bg+=sv(pv*n+r0),be+=rv(pv*n+r0);
   mem.push_back(std::move(m)),bt.push_back(lam*double(bg)-2e-6*double(be)-ib*double(bd)),p=r+1;
  }
  G=int(L.size());if(G>512)return false;nw=(G+63)/64;
  vi fa(n,G),lb(n,-1),fr(n,G),ll0(n,-1);
  for(int p=0;p<n;++p)for(int g=0;g<G;++g){
   if(L[g]>p&&fa[p]==G)fa[p]=g;
   if(Re[g]>=p&&fr[p]==G)fr[p]=g;
   if(Re[g]<p)lb[p]=g;
   if(L[g]<=p)ll0[p]=g;
  }
  ic.assign(G,{});
  for(int g=0;g<G;++g)for(int x:mem[g]){
   int a=fr[lo[x]],b=ll0[hi[x]];
   for(int u:pred[x])a=max(a,bo[u]<0?fa[s.pos[u]]:bo[u]);
   for(int v:succ[x])b=min(b,bo[v]<0?lb[s.pos[v]]:bo[v]);
   for(int d=a;d<=b;++d)if(d!=g)ic[d].push_back(x);
  }
  return true;
 }
 bool dp(int g,const vi& ag,vi& out,double& ot)const{
  int s=int(ag.size()),fl=(1<<s)-1,l0=lw[g],r0=rw[g],bp=L[g];
  if(s==1){int a=ag[0];if(bp<lo[a]||bp>hi[a])return false;ot=aw(l0,a)+aw(a,r0),out=ag;return true;}
  int nd[MAX_S]={},sn[1<<MAX_S]={};uint8_t pv[(1<<MAX_S)*MAX_S];
  double w[MAX_S][MAX_S],lt[MAX_S],rt[MAX_S],py[MAX_S],vl[(1<<MAX_S)*MAX_S];ll os[1<<MAX_S];
  for(int i=0;i<s;++i){
   int ai=ag[i];lt[i]=aw(l0,ai),rt[i]=aw(ai,r0),py[i]=double(pin[ai])*ib;
   for(int j=0;j<s;++j){if(i!=j&&has(rset,ag[j],ai))nd[i]|=1<<j;w[j][i]=aw(ag[j],ai);}
  }
  os[0]=0;for(int m=1;m<=fl;++m)os[m]=os[m&(m-1)]+O[ag[ctz(m)]];
  for(int i=0;i<s;++i)if(!nd[i]&&lo[ag[i]]<=bp&&bp<=hi[ag[i]]){int m=1<<i;vl[m*s+i]=lt[i],sn[m]=m,pv[m*s+i]=uint8_t(s);}
  for(int m=1;m<fl;++m){
   int ls0=sn[m];if(!ls0)continue;int p=bp+popc(m);double om=double(os[m]);
   for(int z=~m&fl;z;z&=z-1){
    int j=ctz(z);if((nd[j]&~m)||p<lo[ag[j]]||p>hi[ag[j]])continue;
    int ls=ls0,ar=ctz(ls);double tp=vl[m*s+ar]+w[ar][j];
    for(ls&=ls-1;ls;ls&=ls-1){int h=ctz(ls);double v=vl[m*s+h]+w[h][j];if(v>tp)tp=v,ar=h;}
    int ds=m|1<<j;vl[ds*s+j]=tp-py[j]*om,sn[ds]|=1<<j,pv[ds*s+j]=uint8_t(ar);
   }
  }
  int ls=sn[fl];if(!ls)return false;
  int bl=ctz(ls);double bv=vl[fl*s+bl]+rt[bl];
  for(ls&=ls-1;ls;ls&=ls-1){int h=ctz(ls);double v=vl[fl*s+h]+rt[h];if(v>bv)bv=v,bl=h;}
  ot=bv,out.resize(s);
  for(int m=fl,c=bl,t=s-1;t>=0;--t){out[t]=ag[c];int q=pv[m*s+c];m^=1<<c,c=q;}
  return true;
 }
 bool graph(vector<pair<double,pair<int,vi>>>& iws,double dl){
  eg.assign(size_t(n)*n,NINF),adj.assign(n,{}),iws.clear();
  for(int g=0;g<G;++g){
   if(elapsed()>=dl)return false;
   const vi& b=mem[g];int s=ln[g],fl=(1<<s)-1,l0=lw[g],r0=rw[g],bp=L[g];if(!s)continue;
   ll os[1<<MAX_S],ps[1<<MAX_S];int sz[1<<MAX_S],au[1<<MAX_S],ia[MAX_S]={},id[MAX_S]={};
   double w[MAX_S][MAX_S],lt[MAX_S],rt[MAX_S],F[(1<<MAX_S)*MAX_S],Rd[(1<<MAX_S)*MAX_S];
   for(int i=0;i<s;++i){
    lt[i]=aw(l0,b[i]),rt[i]=aw(b[i],r0);
    for(int j=0;j<s;++j){
     if(i!=j&&has(rset,b[j],b[i]))ia[i]|=1<<j;
     if(i!=j&&has(rset,b[i],b[j]))id[i]|=1<<j;
     w[j][i]=aw(b[j],b[i]);
    }
   }
   os[0]=ps[0]=0,sz[0]=au[0]=0;
   for(int m=1;m<=fl;++m){int j=ctz(m),pm=m&(m-1);os[m]=os[pm]+O[b[j]],ps[m]=ps[pm]+pin[b[j]],sz[m]=sz[pm]+1,au[m]=au[pm]|ia[j];}
   int Fs[1<<MAX_S]={},Rs[1<<MAX_S]={};
   for(int i=0;i<s;++i){
    if(lo[b[i]]<=bp&&bp<=hi[b[i]])F[(1<<i)*s+i]=lt[i],Fs[1<<i]=1<<i;
    int rp=bp+s-1;if(lo[b[i]]<=rp&&rp<=hi[b[i]])Rd[(1<<i)*s+i]=rt[i],Rs[1<<i]=1<<i;
   }
   for(int m=1;m<fl;++m){
    if(Fs[m]){
     int p=bp+sz[m];double om=double(os[m]);
     for(int z=~m&fl;z;z&=z-1){
      int j=ctz(z);if((id[j]&m)||p<lo[b[j]]||p>hi[b[j]])continue;
      int ls=Fs[m];double tp=NINF;for(;ls;ls&=ls-1){int h=ctz(ls);tp=max(tp,F[m*s+h]+w[h][j]);}
      int ds=m|1<<j;F[ds*s+j]=tp-ib*double(pin[b[j]])*om,Fs[ds]|=1<<j;
     }
    }
    if(Rs[m]){
     int p=bp+s-1-sz[m];double pm=double(ps[m]);
     for(int z=~m&fl;z;z&=z-1){
      int j=ctz(z);if((ia[j]&m)||p<lo[b[j]]||p>hi[b[j]])continue;
      int fs=Rs[m];double tp=NINF;for(;fs;fs&=fs-1){int h=ctz(fs);tp=max(tp,w[j][h]+Rd[m*s+h]);}
      int ds=m|1<<j;Rd[ds*s+j]=tp-ib*double(O[b[j]])*pm,Rs[ds]|=1<<j;
     }
    }
   }
   if(s>=2&&Fs[fl]){
    double bv=NINF;for(int ls=Fs[fl];ls;ls&=ls-1){int h=ctz(ls);bv=max(bv,F[fl*s+h]+rt[h]);}
    if(bv>bt[g]+1e-13){vi o;double dt;if(dp(g,b,o,dt)&&o!=b&&dt>bt[g]+1e-13)iws.push_back({dt-bt[g],{g,std::move(o)}});}
   }
   double og=double(Ob[g]),pg=double(Pa[g]),bgt=bt[g],ms=3.0*(lam*100000.0+0.002)+0.02,md=0.5*ib*50000.0*10000.0;
   double Lv[1<<MAX_S],Uv[1<<MAX_S];
   for(int ai:ic[g]){
    double ao=double(O[ai]),ap=double(pin[ai]);int gs=bo[ai];
    if(ib*(ao*double(Pa[gs]-Pa[g])+ap*double(Ob[gs]-Ob[g]))+ms+md<-0.02)continue;
    int aa=0,ad=0;for(int j=0;j<s;++j){if(has(rset,b[j],ai))aa|=1<<j;if(has(rset,ai,b[j]))ad|=1<<j;}
    double pi=psi(ai),lwa=aw(l0,ai),arw=aw(ai,r0),ato[MAX_S],toa[MAX_S];
    for(int j=0;j<s;++j)toa[j]=aw(b[j],ai),ato[j]=aw(ai,b[j]);
    for(int m=0;m<fl;++m){
     if(sz[m]>=s)continue;
     int p=bp+sz[m];
     if((ad&m)||p<lo[ai]||p>hi[ai])Lv[m]=NINF;
     else if(!m)Lv[0]=lwa;
     else{double tp=NINF;for(int ls=Fs[m];ls;ls&=ls-1){int x=ctz(ls);tp=max(tp,F[m*s+x]+toa[x]);}Lv[m]=tp;}
     if(aa&m)Uv[m]=NINF;
     else if(!m)Uv[0]=arw;
     else{double tp=NINF;for(int fs=Rs[m];fs;fs&=fs-1){int y=ctz(fs);tp=max(tp,ato[y]+Rd[m*s+y]);}Uv[m]=tp;}
    }
    for(int ix=0;ix<s;++ix){
     int ao0=b[ix],rm=fl^(1<<ix);double bi=NINF;
     for(int m=rm;;m=(m-1)&rm){
      int c=rm^m;
      if(Lv[m]>-1e200&&Uv[c]>-1e200&&!(au[m]&c))bi=max(bi,Lv[m]+Uv[c]-ib*(ap*double(os[m])+(double(os[m])+ao)*double(ps[c])));
      if(!m)break;
     }
     if(bi<=-1e200)continue;
     double dO=ao-double(O[ao0]),dP=ap-double(pin[ao0]);
     double gt=(bi-bgt)-ib*(dO*pg+dP*og-0.5*dO*dP)+pi-psi(ao0);
     eg[size_t(ai)*n+ao0]=gt,adj[ai].push_back({ao0,gt});
    }
   }
  }
  for(int a=0;a<n;++a)sort(adj[a].begin(),adj[a].end(),[](const AE& x,const AE& y){return x.gt>y.gt;});
  return true;
 }
 bool vprec(const int* nd,int k)const{
  int ds[MAX_K];for(int r=0;r<k;++r)ds[r]=bo[nd[(r+1)%k]];
  for(int r=0;r<k;++r)for(int s=0;s<k;++s)if(r!=s&&has(rset,nd[r],nd[s])&&ds[r]>=ds[s])return false;
  return true;
 }
 double dskew(const int* nd,int k)const{
  int gb[MAX_K];double dO[MAX_K],dP[MAX_K],sk=0;
  for(int r=0;r<k;++r){int ai=nd[r],ao=nd[(r+1)%k];gb[r]=bo[ao],dO[r]=double(O[ai]-O[ao]),dP[r]=double(pin[ai]-pin[ao]);}
  for(int r=0;r<k;++r)for(int s=0;s<k;++s)if(gb[r]<gb[s])sk+=dO[r]*dP[s]-dO[s]*dP[r];
  return 0.5*sk;
 }
 RR round(const State& s,int sm,double mu,Rng& rng,double dl){
  RR rs;double cv=val_of(s.G,s.E,s.C);rs.ord=s.ord,rs.val=cv;
  lam=1.0/max(1LL,Q_SUM+s.G),ib=mu/double(B);
  if(!part(s,sm,rng))return rs;
  vector<pair<double,pair<int,vi>>> iws;if(!graph(iws,dl))return rs;
  vector<CC> cs;
  auto push=[&](double est,const int* nd,int k){
   CC cc;cc.est=est,cc.len=k;int bi=0;
   for(int i=1;i<k;++i)if(nd[i]<nd[bi])bi=i;
   for(int i=0;i<k;++i)cc.nd[i]=nd[(bi+i)%k];
   cs.push_back(cc);
  };
  for(int u=0;u<n;++u)for(auto& e:adj[u]){
   if(e.gt<=0)break;
   int v=e.to;double r=eg[size_t(v)*n+u];
   if(r<=-1e200||e.gt+r<=1e-13)continue;
   int nd[2]={u,v};if(vprec(nd,2))push(e.gt+r,nd,2);
  }
  vector<BS> fr,nf;vi sv0(n,-1);int st=0;
  for(int u0=0;u0<n;++u0){
   if(elapsed()>=dl)break;
   if(adj[u0].empty()||adj[u0][0].gt<=0)continue;
   int b0=bo[u0],pd=0;fr.clear();
   for(auto& e:adj[u0]){
    if(e.gt<=0||int(fr.size())>=WB)break;
    BS b;b.sc=e.gt,b.cur=e.to,b.len=2,b.p[0]=u0,b.p[1]=e.to;b.m.set(b0),b.m.set(bo[e.to]);fr.push_back(b);
   }
   for(int dp=2;dp<=MAX_K&&!fr.empty();++dp){
    for(auto& b:fr)if(dp>=3&&pd<6){
     double cg=eg[size_t(b.cur)*n+u0];
     if(cg>-1e200&&b.sc+cg>-5e-5){double es=b.sc+cg-ib*dskew(b.p,b.len);if(es>1e-12&&vprec(b.p,b.len))push(es,b.p,b.len),++pd;}
    }
    if(dp==MAX_K)break;
    nf.clear();
    for(auto& b:fr){
     auto& al=adj[b.cur];int lm=min(int(al.size()),FAN);
     for(int ei=0;ei<lm;++ei){
      auto& e=al[ei];if(b.sc+e.gt<=0)break;
      int nx=e.to;if(nx==u0)continue;int bn=bo[nx];if(b.m.has(bn))continue;
      bool ok=true;for(int r=0;r+1<b.len;++r){int dr=bo[b.p[r+1]];if((has(rset,b.p[r],b.cur)&&dr>=bn)||(has(rset,b.cur,b.p[r])&&bn>=dr)){ok=false;break;}}
      if(!ok)continue;
      BS nb=b;nb.sc+=e.gt,nb.cur=nx,nb.p[nb.len++]=nx,nb.m.set(bn);nf.push_back(nb);
     }
    }
    if(nf.empty())break;
    sort(nf.begin(),nf.end(),[](const BS& a,const BS& b){return a.sc>b.sc;});
    fr.clear(),++st;
    for(auto& nb:nf){if(sv0[nb.cur]==st)continue;sv0[nb.cur]=st,fr.push_back(nb);if(int(fr.size())>=WB)break;}
   }
  }
  vi ao=s.ord;double av0=cv;BMask us;int ap=0;
  if(!cs.empty()){
   sort(cs.begin(),cs.end(),[](const CC& a,const CC& b){return a.est>b.est;});
   vector<u64> sh;vi si;int tm=0;
   for(int ci=0;ci<int(cs.size())&&tm<120;++ci){
    auto& cc=cs[ci];u64 h=u64(cc.len);for(int i=0;i<cc.len;++i)h=h*1315423911ULL^u64(cc.nd[i]+1);
    bool dup=false;for(size_t z=0;z<sh.size();++z)if(sh[z]==h&&cs[si[z]].len==cc.len&&equal(cs[si[z]].nd,cs[si[z]].nd+cc.len,cc.nd)){dup=true;break;}
    if(dup)continue;
    sh.push_back(h),si.push_back(ci);
    BMask bm;for(int r=0;r<cc.len;++r)bm.set(bo[cc.nd[r]]);
    if(us.ov(bm,nw))continue;
    ++tm;
    vi to=ao;bool ok=true;
    for(int r=0;r<cc.len;++r){
     int ai=cc.nd[r],ao0=cc.nd[(r+1)%cc.len],g=bo[ao0];vi bf=mem[g],no;
     for(int& a:bf)if(a==ao0){a=ai;break;}
     double dt;if(!dp(g,bf,no,dt)){ok=false;break;}
     for(int i=0;i<ln[g];++i)to[L[g]+i]=no[i];
    }
    if(!ok||!order_ok(to,lo,hi,false))continue;
    State ck;ck.build(to);double nv=val_of(ck.G,ck.E,ck.C);
    if(nv<=av0+1e-13)continue;
    if(ck.C>B){++rs.bb;continue;}
    ao=std::move(to),av0=nv,us.mg(bm,nw),++ap;
   }
  }
  if(!iws.empty()){
   sort(iws.begin(),iws.end(),[](const auto& a,const auto& b){return a.first>b.first;});
   for(auto& [dg,pg]:iws){
    (void)dg;int g=pg.first;if(us.has(g))continue;
    vi to=ao;for(int i=0;i<ln[g];++i)to[L[g]+i]=pg.second[i];
    if(!order_ok(to,lo,hi,false))continue;
    State ck;ck.build(to);
    if(ck.C<=B){double nv=val_of(ck.G,ck.E,ck.C);if(nv>av0+1e-13)ao=std::move(to),av0=nv,us.set(g),++ap;}
   }
  }
  if(ap)rs.imp=true,rs.ord=std::move(ao),rs.val=av0;
  return rs;
 }
};

vi anneal(const vi& start,double until,double hot,bool ucf,bool usl){
 State s;s.build(start);vi best=s.ord;
 if(n<3){
  if(n==2&&sw_ok(s,0,1)){Delta d=sw_d(s,0,1);if(s.C+d.c<=B&&val_of(s.G+d.g,s.E+d.e,s.C+d.c)>val_of(s.G,s.E,s.C))swap(best[0],best[1]);}
  return best;
 }
 Rng rng;vd lu(1<<16);for(int k=0;k<(1<<16);++k)lu[k]=log((k+0.5)/65536.0);
 LS=min(LS,n-1);if(pen.size()!=size_t(n)*n)build_penalty();
 weight=1.0;build_lists_pos(s,ucf);
 double bg=elapsed(),sp=max(until-bg,1e-3),lstep=sp<0.5?0.15:(weak_links?0.025:0.02),nxl=lstep;
 double ib=1.0/double(B),iq=1.0/max(double(Q_SUM+s.G),1e-9),sc=0;int sm=0;
 for(int k=0;k<20000&&sm<2000;++k){
  int f=rng.below(n),a,b;run_range(s,f,1,a,b);if(a==b)continue;
  int to=a+rng.below(b-a);if(to>=f)++to;
  Delta d=to>f?bk_d(s,f,f,to):bk_d(s,to,f-1,f);
  sc+=fabs(double(d.g)*iq-2e-6*double(d.e)-double(d.c)*ib),++sm;
 }
 sc=max(sc/max(sm,1),1e-12);
 double h0=(weak_links&&hot>0.15)?0.15:hot;
 double th=h0*sc,tc=COLD*sc,tmp=th,cur=val_of(s.G,s.E,s.C),bv=cur,lsh=LSH,csh=0.3,fnd[2]={0,0},cs=0,sl=bg;
 ll tr[2]={0,0},dn[2]={0,0},ct[2]={0,0};int cev=CE;
 auto link_score=[&](int t){
  if(t<0||t+1>=n)return 0.0;
  int e=s.ord[t]*n+s.ord[t+1];
  return double(sv(e))*iq-2e-6*rv(e);
 };
 auto weak=[&](int a){
  if(weak_links)for(int j=0;j<3;++j){
   int b=rng.below(n-1);
   if(link_score(a)>link_score(b))a=b;
  }
  return a;
 };
 auto save=[&](int tp){double rl=cur+(weight-1)*(double(s.C)/B);if(rl>bv)fnd[tp]+=rl-bv,bv=rl,best=s.ord;};
 for(ll it=0;;++it){
  if(!(it&1023)){
   double fr=(elapsed()-bg)/sp;if(fr>=1)break;
   if(ucf&&(fr<0.65||weight!=1))weight=1+clamp((0.65-fr)/0.45,0.0,1.0),ib=weight/B,cur=val_of(s.G,s.E,s.C);
   tmp=th*pow(tc/th,usl?(weak_links?0.55*fr+0.45*pow(fr,8):0.40*fr+0.60*pow(fr,12)):fr);
   if(fr>=nxl){
    build_lists_pos(s,ucf),nxl+=lstep;
    double bl=double(dn[1])/double(max<ll>(tr[1],1)),bp=double(dn[0])/double(max<ll>(tr[0],1));
    if(bl+bp>0)lsh=0.5*lsh+0.5*min(90.0,max(5.0,100*bl/(bl+bp)));
    tr[0]=tr[1]=dn[0]=dn[1]=0;
    if(ct[1]){
     double nw=elapsed(),os=max(nw-sl-cs,1e-9);cs=max(cs,1e-9);
     if(fnd[0]+fnd[1]>0){double bc=fnd[1]/cs,bo=fnd[0]/os;csh=0.5*csh+0.5*min(0.8,max(0.05,bc/(bc+bo)));}
     cev=int(min(60000.0,1+(1-csh)/csh*(cs/double(ct[1])*double(max<ll>(ct[0],1))/os)));
     fnd[0]=fnd[1]=cs=0,ct[0]=ct[1]=0,sl=nw;
    }
   }
  }
  u64 r=rng.next();int kd=int((r>>16)%100),i,j,k=-1,la=-1,lb=-1,lln=1;bool sr=false;
  if(int((r>>30)%PE)==0){
   if(pair_mv(s,rng.next(),ib,cur+tmp*lu[r&65535]))cur=val_of(s.G,s.E,s.C),iq=1.0/max(double(Q_SUM+s.G),1e-9),save(0);
   continue;
  }
  if(cev&&int((r>>48)%cev)==0){
   double bf=elapsed();
   if(chain_mv(s,weak(rng.below(n-1)),cur+tmp*lu[r&65535],ib))cur=val_of(s.G,s.E,s.C),iq=1.0/max(double(Q_SUM+s.G),1e-9),save(1);
   cs+=elapsed()-bf,++ct[1];continue;
  }
  ++ct[0];bool fl=kd<lsh;++tr[fl];
  if(fl){
   u64 qfl=rng.next();
   int a=weak_links&&((r>>22)&1)?s.ord[weak(rng.below(n-1))]:rng.below(n);if(!ncnt[a])continue;
   int b=nof[size_t(a)*LS+int(((r>>24)&255)*ncnt[a]>>8)],pa=s.pos[a],pb=s.pos[b];
   if(pb==pa+1)continue;
   int L=1+int((r>>32)%3),pk=int((r>>40)&255);la=a,lb=b,lln=L;
   bool sd=(r>>34)&1,si=(r>>35)&1,wh=(r>>36)&1;
   auto ld=[&](int x){return pcnt[x]?s.pos[pof[size_t(x)*LS+(pk*pcnt[x]>>8)]]:-9;};
   auto fw=[&](int x){return ncnt[x]?s.pos[nof[size_t(x)*LS+(pk*ncnt[x]>>8)]]:-9;};
   auto wscan=[&](int l,int h){
    if(l>h)return l;
    int bt=l;double bs=link_score(l);
    for(int x=l+1;x<=h;++x){double v=link_score(x);if(v<bs)bs=v,bt=x;}
    return bt;
   };
   bool w3=weak_links&&((qfl>>4)&3)==0;
   if(pb>pa){
    if(si){i=pa+1,j=pb-1,k=w3?wscan(pb,min(n-1,pb+24)):!sd?pb+L-1:wh?ld(s.ord[i]):fw(s.ord[j])-1;if(k<pb||k>=n)continue;}
    else{j=pa,k=pb-1,i=w3?wscan(max(-1,pa-24),pa-1)+1:!sd?pa-L+1:wh?ld(s.ord[j+1])+1:fw(s.ord[k]);if(i<0||i>pa)continue;}
   }else{
    i=pb,k=pa;
    if(w3)j=si?wscan(pb,min(pa-1,pb+24)):wscan(max(pb,pa-24),pa-1);
    else if(!sd)j=si?pb+L-1:pa-L;else if(wh)j=i>0?fw(s.ord[i-1])-1:-1;else j=k+1<n?ld(s.ord[k+1]):-1;
    if(j<pb||j>=pa)continue;
   }
   if(!all_full&&!bk_bits(s,i,j,k)){
    double nv=0;if(try_xswap(s,la,lb,lln,ib,tmp*lu[r&65535],cur,nv))++dn[1],cur=nv,iq=1.0/max(double(Q_SUM+s.G),1e-9),save(0);
    continue;
   }
  }else if((r>>44)%10<3){
   i=rng.below(n);int x=s.ord[i],f=lo[x],l=hi[x];
   for(int p:pred[x])f=max(f,s.pos[p]+1);
   for(int u:succ[x])l=min(l,s.pos[u]-1);
   if((r>>32)&1)f=max(f,i-16),l=min(l,i+16);
   if(f==l)continue;
   j=f+rng.below(l-f);if(j>=i)++j;
   if(lo[s.ord[j]]>i||hi[s.ord[j]]<i)continue;
   if(i>j)swap(i,j);
  }else{
   int L=(r>>24)%10<7?1:2+int((r>>28)&1);if(L>=n)continue;
   int f=rng.below(n-L+1);
   if(L==1&&drag_on&&rng.below(100)<DS){
    u64 q=rng.next();Delta d;int to=drag_best(s,f,q&1,iq,ib,d);
    if(to>=0){
     if(s.C+d.c>B)continue;
     double thr=tmp*lu[r&65535];
     if(double(d.g)*iq-2e-6*double(d.e)-double(d.c)*ib<thr)continue;
     double nx=val_of(s.G+d.g,s.E+d.e,s.C+d.c);
     if(nx-cur<thr||!drag_ch(s,f,to,d))continue;
     int a=min(f,to),b=max(f,to);copy(dseg.begin(),dseg.begin()+(b-a+1),s.ord.begin()+a);
     s.refresh(a,b),s.G+=d.g,s.E+=d.e,s.C+=d.c,++dn[0],cur=nx,iq=1.0/max(double(Q_SUM+s.G),1e-9),save(0);
     continue;
    }
   }
   int a,b;run_range(s,f,L,a,b);if((r>>32)&1)a=max(a,f-16),b=min(b,f+16);if(a==b)continue;
   int to=a+rng.below(b-a);if(to>=f)++to;
   if(to>f)i=f,j=f+L-1,k=to+L-1;else i=to,j=f-1,k=f+L-1;
   sr=true;
  }
  ll c=k<0?sw_c(s,i,j):bk_c(s,i,j,k);if(s.C+c>B)continue;
  Delta d=k<0?sw_d(s,i,j,c):bk_d(s,i,j,k,c);double thr=tmp*lu[r&65535];
  if(double(d.g)*iq-2e-6*double(d.e)-double(d.c)*ib<thr)continue;
  double nx=val_of(s.G+d.g,s.E+d.e,s.C+d.c);if(nx-cur<thr)continue;
  if(k<0){if(!sw_ok(s,i,j))continue;swap(s.ord[i],s.ord[j]);s.refresh(i,j);}
  else{
   if(!sr&&!bk_ok(s,i,j,k)){
    if(!all_full&&fl){double nv=0;if(try_xswap(s,la,lb,lln,ib,thr,cur,nv))++dn[1],cur=nv,iq=1.0/max(double(Q_SUM+s.G),1e-9),save(0);}
    continue;
   }
   rotb(s.ord,i,j,k);s.refresh(i,k);
  }
  s.G+=d.g,s.E+=d.e,s.C+=d.c,++dn[fl],cur=nx,iq=1.0/max(double(Q_SUM+s.G),1e-9),save(0);
 }
 weight=1;return best;
}

void shift_b(State& s,int i,int j,int k,ll c){rotate(s.ord.begin()+i,s.ord.begin()+j+1,s.ord.begin()+k+1);s.refresh(i,k);s.C+=c;}

void descend(State& s){
 for(bool im=true;im&&s.C>B;){
  im=false;
  for(int f=0;f<n;++f){
   int a,b,to=f;run_range(s,f,1,a,b);ll ls=0;
   for(int t=a;t<=b;++t){if(t==f)continue;ll c=t>f?bk_c(s,f,f,t):bk_c(s,t,f-1,f);if(c<ls)ls=c,to=t;}
   if(to==f)continue;
   if(to>f)shift_b(s,f,f,to,ls);else shift_b(s,to,f-1,f,ls);
   im=true;
  }
  for(int i=0;i+1<n;++i)for(int j=i+1;j<n&&j<=hi[s.ord[i]];++j){
   if(!sw_ok(s,i,j))continue;
   ll c=sw_c(s,i,j);if(c>=0)continue;
   swap(s.ord[i],s.ord[j]);s.refresh(i,j);s.C+=c;im=true;
  }
 }
}

vi cheapen(const vi& start,double until,double ht){
 State s;s.build(start);if(n<3||elapsed()>=until)return s.ord;
 if(ht<1)descend(s);
 if(s.C<=B)return s.ord;
 vi best=s.ord;ll bc=s.C;Rng rng;double sc=0;int sm=0;
 for(int t=0;t<20000&&sm<2000;++t){
  int f=rng.below(n),a,b;run_range(s,f,1,a,b);if(a==b)continue;
  int to=a+rng.below(b-a);if(to>=f)++to;
  sc+=fabs(double(to>f?bk_c(s,f,f,to):bk_c(s,to,f-1,f))),++sm;
 }
 sc=max(sc/max(sm,1),1.0);int pn=0;for(int a=0;a<n;++a)pn+=lo[a]==hi[a];
 int ssh=3+6*pn/n;double rs=elapsed(),rd=CR,tmp=ht*sc;
 for(ll it=0;;++it){
  if(!(it&1023)){
   double nw=elapsed(),fr=(nw-rs)/rd;
   if(fr>=1||nw>=until){descend(s);if(s.C<bc)bc=s.C,best=s.ord;if(bc<=B||nw>=until)break;rs=nw,rd*=2,ht=CH;continue;}
   tmp=ht*sc*pow(1e-8,fr);
  }
  u64 r=rng.next();int kd=int(r%10),i,j,k=-1;bool sr=false;
  if(kd<ssh){
   i=rng.below(n);int x=s.ord[i],f=lo[x],l=hi[x];
   for(int p:pred[x])f=max(f,s.pos[p]+1);
   for(int u:succ[x])l=min(l,s.pos[u]-1);
   if((r>>20)&7)f=max(f,i-30),l=min(l,i+30);
   if(f>=l)continue;
   j=f+rng.below(l-f);if(j>=i)++j;if(i>j)swap(i,j);if(!sw_ok(s,i,j))continue;
  }else if(kd<ssh+2){
   int lx=1+rng.below(1<<int((r>>8)%6)),ly=1+rng.below(1<<int((r>>12)%6));
   if(lx+ly>n)continue;
   i=rng.below(n-lx-ly+1),j=i+lx-1,k=j+ly;
  }else{
   int L=1+int((r>>8)%3);if(L>=n)continue;int f=rng.below(n-L+1),a,b;run_range(s,f,L,a,b);
   if(a==b)continue;
   int to=a+rng.below(b-a);if(to>=f)++to;
   if(to>f)i=f,j=f+L-1,k=to+L-1;else i=to,j=f-1,k=f+L-1;sr=true;
  }
  ll c=k<0?sw_c(s,i,j):bk_c(s,i,j,k);
  if(c>0&&double(c)>-tmp*log((double(r>>40)+0.5)/16777216.0))continue;
  if(k<0){swap(s.ord[i],s.ord[j]);s.refresh(i,j);s.C+=c;}
  else{if(!sr&&!bk_ok(s,i,j,k))continue;shift_b(s,i,j,k,c);}
  if(s.C<=B)return s.ord;
 }
 return best;
}

double pts_of(const vi& o){State s;s.build(o);return s.C>B?-HUGE_VAL:val_of(s.G,s.E,s.C);}

vi greedy_ord(double gw){
 vi br(n),w(n),due(n),ord;for(int a=0;a<n;++a)br[a]=a,w[a]=int(pred[a].size());
 stable_sort(br.begin(),br.end(),smith);vc pl(n,0);vl ob(n),pb(n);
 ll oa=0,c=0;for(int a=0;a<n;++a)oa+=O[a],c+=pout[a]*O[a];double ib=1.0/double(B);
 for(int k=0;k<n;++k){
  ll or0=0,pr=0,in=0;fill(due.begin(),due.end(),0);
  for(int a:br)if(!pl[a])ob[a]=or0,pb[a]=pr,in+=pin[a]*or0,or0+=O[a],pr+=pin[a],++due[hi[a]];
  int last=n-1;for(int b=k,rn=0;b<n;++b)if((rn+=due[b])==b-k+1){last=b;break;}
  ll tk=L0+oa-or0;int bf=k?ord[k-1]:-1,best=-1;double bv=0;
  for(int a=0;a<n;++a){
   if(pl[a]||w[a]||lo[a]>k||hi[a]>last||(k&&!arc_ok[bf*n+a]))continue;
   ll pl0=pr-pin[a],rs=pl0*(tk+O[a])+in-pin[a]*ob[a]-O[a]*(pl0-pb[a]);
   if(c+pin[a]*tk+rs>B)continue;
   double v=-double(pin[a]*tk+rs)*ib+(k?gw*double(sv(bf*n+a))-2e-6*double(rv(bf*n+a)):0);
   if(best<0||v>bv)best=a,bv=v;
  }
  if(best<0)return {};
  pl[best]=1,c+=pin[best]*tk,ord.push_back(best);for(int u:succ[best])--w[u];
 }
 return ord;
}

bool only_pins(){int p=0;for(int a=0;a<n;++a){if(!succ[a].empty()||(!is_full(a)&&hi[a]>lo[a]))return false;p+=!is_full(a);}return p&&4*p<=n;}
bool only_prec(){bool any=false;for(int a=0;a<n;++a){if(!is_full(a))return false;any|=!succ[a].empty();}return any;}
bool pinned_chains(){
 ll ln=0,tw=0;for(ll o:O)ln+=o;int fx=0,ed=0;
 for(int a=0;a<n;++a){
  if(succ[a].size()>1||pred[a].size()>1||(!is_full(a)&&glo[a]!=ghi[a]))return false;
  ed+=int(succ[a].size()),fx+=!is_full(a),tw+=pin[a]*(2*L0+ln-O[a])+2*O[a]*pout[a];
 }
 return fx&&2*ed>=n&&5*tw>=8*B;
}

vi improve(vi ord,double until){
 if(n<4)return ord;
 State s;s.build(ord);Rng rng;
 int w=min(n,60),stp=1500*w;double inv=1.0/B,best=val_of(s.G,s.E,s.C),lu[4096];
 for(int i=0;i<4096;++i)lu[i]=log((i+0.5)/4096);
 while(elapsed()<until){
  int lw=rng.below(n-w+1),hg=lw+w,cn=0;double cur=best,sc=0,tmp=0;
  for(int it=-1024;it<stp;++it){
   if(it>=0&&!(it&511)){if(!cn)break;if(elapsed()>=until)return ord;tmp=0.085*sc/cn*pow(0.03,double(it)/stp);}
   u64 r=rng.next();int i,j,k=-1;
   if((r>>32)%10<3){i=lw+rng.below(w),j=lw+rng.below(w);if(i>j)swap(i,j);if(i==j||!sw_ok(s,i,j))continue;}
   else{
    int L=(r>>16)%4?1:2+int(r>>63),f=lw+rng.below(w+1-L),a,b;
    run_range(s,f,L,a,b);a=max(a,lw),b=min(b,hg-L);if(a>=b)continue;
    int to=a+rng.below(b-a);if(to>=f)++to;
    if(to>f)i=f,j=f+L-1,k=to+L-1;else i=to,j=f-1,k=f+L-1;
   }
   Delta d=k<0?sw_d(s,i,j):bk_d(s,i,j,k);if(s.C+d.c>B)continue;
   double bd=double(d.g)/max(1.0,double(Q_SUM+s.G))-2e-6*d.e-inv*d.c;
   if(it<0){sc+=fabs(bd),++cn;continue;}
   double tg=tmp*lu[r&4095];if(bd<tg)continue;
   double v=val_of(s.G+d.g,s.E+d.e,s.C+d.c);if(v-cur<tg)continue;
   if(k<0)swap(s.ord[i],s.ord[j]);else rotb(s.ord,i,j,k);
   s.refresh(i,k<0?j:k),s.G+=d.g,s.E+=d.e,s.C+=d.c,cur=v;
   if(v>best)best=v,ord=s.ord;
  }
  s.build(ord);
 }
 return ord;
}

vi late_vlsn(const vi& start,Vlsn& bv,double until,double hot){
 int pn=0;for(int a=0;a<n;++a)pn+=lo[a]==hi[a];
 if(!pn||n<20)return anneal(start,until,hot,cf,slow);
 double bg=elapsed(),sp=max(until-bg,1e-3);
 vi best=anneal(start,bg+0.80*sp,hot,cf,slow);if(elapsed()>=until)return best;
 weight=1.0;State s;s.build(best);double bv0=val_of(s.G,s.E,s.C);Rng rng;int dr=0;
 while(elapsed()<until){
  double vdl=min(until,elapsed()+0.30);int sm=dr>=6?8:7,mr=dr>=6?4:20,bd=0;bool vg=false;
  for(int r=0;r<mr&&elapsed()<vdl;++r){
   RR rs=bv.round(s,sm,1.0,rng,vdl);
   if(!rs.imp&&rs.bb&&elapsed()<vdl)rs=bv.round(s,sm,1.6,rng,vdl);
   if(rs.imp&&rs.val>bv0+1e-13)bv0=rs.val,best=rs.ord,s.build(best),vg=true,dr=bd=0;
   else if(++dr,++bd,bd>=4||(dr>=6&&sm==7))break;
  }
  if(elapsed()>=until)break;
  vi cd=anneal(best,min(until,elapsed()+0.15),HOTP,false,false);State ck;ck.build(cd);
  double cv=val_of(ck.G,ck.E,ck.C);bool sg=false;
  if(ck.C<=B&&cv>bv0+1e-13)bv0=cv,best=std::move(cd),s.build(best),sg=true,dr=0;
  if(!vg&&!sg){
   double rm=until-elapsed();
   if(rm>0.01){
    vi im=improve(best,elapsed()+0.5*rm);State ic;ic.build(im);double iv=val_of(ic.G,ic.E,ic.C);
    if(ic.C<=B&&iv>bv0+1e-13)bv0=iv,best=std::move(im),s.build(best);
    while(elapsed()<until){
     RR rs=bv.round(s,8,1.0,rng,until);
     if(rs.imp&&rs.val>bv0+1e-13)bv0=rs.val,best=rs.ord,s.build(best);else break;
    }
    if(elapsed()<until){
     vi i2=improve(best,until);State c2;c2.build(i2);
     if(c2.C<=B&&val_of(c2.G,c2.E,c2.C)>bv0+1e-13)best=std::move(i2);
    }
   }
   break;
  }
 }
 return best;
}

vi two_stages(const vi& start,Vlsn& bv){
 if(!only_pins())return late_vlsn(start,bv,TIME_LIMIT,HOT);
 vi tl=lo,th=hi;lo.assign(n,0),hi.assign(n,n-1);build_arc_ok();
 bool pf=all_full;all_full=true;
 vi fr=anneal(start,elapsed()+SS/100.0*(TIME_LIMIT-elapsed()),HOT,false,slow);
 all_full=pf,lo=tl,hi=th;build_arc_ok();
 vi rk(n);for(int k=0;k<n;++k)rk[fr[k]]=k;
 vi bk=build_order(rk);
 if(order_ok(bk,glo,ghi,true)&&cost_of(bk)>B)bk=cheapen(bk,elapsed()+CF*TIME_LIMIT,1);
 return order_ok(bk,glo,ghi,true)&&cost_of(bk)<=B?late_vlsn(bk,bv,TIME_LIMIT,HOT2):late_vlsn(start,bv,TIME_LIMIT,HOT);
}

int main(int argc,char** argv){
 if(argc>1)TIME_LIMIT=atof(argv[1]);
 read_input();glo=lo,ghi=hi,all_full=true;
 for(int a=0;a<n;++a)drag_on|=!succ[a].empty(),all_full&=is_full(a);
 dseg.resize(n),din.resize(n);tighten();
 vi ord=build_order();reduce_edges();
 if(cost_of(ord)>B)ord=cheapen(ord,CF*TIME_LIMIT,1);
 if(cost_of(ord)>B)ord=repair(ord,RE*TIME_LIMIT);
 if(cost_of(ord)>B)ord=cheapen(ord,TIME_LIMIT,CH);
 for(ll q:Q)Q_SUM+=q;
 if(cost_of(ord)<=B){
  State st;st.build(ord);
  vi gr=greedy_ord(1.0/max(double(Q_SUM+st.G),1.0));
  if(!gr.empty()&&pts_of(gr)>pts_of(ord))ord=gr;
  rlist=only_prec(),slow=drag_on||!all_full,cf=slow&&pinned_chains();
  if(n>=8&&drag_on&&!all_full&&!cf){
   ll risk=0,ln=0,tw=0,tk=L0,cmin=0;bool ch=true;vi sm(n);
   for(int e=0;e<n*n;++e)risk+=rv(e);
   for(int a=0;a<n;++a){
    ch&=succ[a].size()<=1&&pred[a].size()<=1;
    ln+=O[a],sm[a]=a;
   }
   for(int a=0;a<n;++a)tw+=pin[a]*(2*L0+ln-O[a])+2*O[a]*pout[a];
   stable_sort(sm.begin(),sm.end(),smith);
   for(int a:sm)cmin+=pin[a]*tk+pout[a]*O[a],tk+=O[a];
   weak_links=!ch&&risk<800LL*n*(n-1)&&(0.5*double(tw)-double(cmin))<0.50*double(B);
   int ec=0;for(int a=0;a<n;++a)ec+=int(succ[a].size());
   dense_dag=ec>2*n;
   int n_pin=0;for(int a=0;a<n;++a)n_pin+=glo[a]==ghi[a];
   sw_in_ch=weak_links&&(n_pin>0||dense_dag);
  }
  Vlsn bv;double end=TIME_LIMIT;
  if(slow)TIME_LIMIT-=0.07*max(0.0,end-elapsed());
  ord=two_stages(ord,bv);
  if(slow)ord=improve(std::move(ord),end);
 }
 string out;
 for(int k=0;k<n;++k)out+=to_string(ord[k]+1)+(k+1<n?' ':'\n');
 fwrite(out.data(),1,out.size(),stdout);
}
