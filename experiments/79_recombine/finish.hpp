struct Parent {
 double score;
 ll sum;
 int prev, next, agent, depth;
};

vi merge_orders(vi a,vi b,bool rev,double until){
 if(pts_of(a)<pts_of(b))swap(a,b);
 State s;s.build(a);
 double iq=1.0/max(1.0,double(Q_SUM+s.G)),best=pts_of(a);
 vi ans=a;
 if(rev)reverse(a.begin(),a.end()),reverse(b.begin(),b.end());
 vi pa(n),pb(n),head((n+1)*(n+1),-1);
 for(int i=0;i<n;++i)pa[a[i]]=pb[b[i]]=i;
 vector<Parent> dp;
 dp.reserve(2*(n+1)*(n+1)+1);
 dp.push_back({0,0,-1,-1,-1,0});
 head[0]=0;
 for(int i=0;i<n;++i){
  if(elapsed()>=until)return ans;
  for(int j=0;j<n;++j){
   int h=head[i*(n+1)+j];
   if(h<0)continue;
   int k=dp[h].depth,slot=rev?n-1-k:k;
   auto add=[&](int x){
    if(slot<lo[x]||slot>hi[x])return;
    int u=i+(a[i]==x),v=j+(b[j]==x);
    while(u<n&&pb[a[u]]<v)++u;
    while(v<n&&pa[b[v]]<u)++v;
    int& to=head[u*(n+1)+v];
    double bv=NINF;
    int from=-1;
    for(int t=h;t>=0;t=dp[t].next){
     int y=dp[t].agent;
     double z=dp[t].score;
     if(y>=0){
      int e=rev?x*n+y:y*n+x;
      z+=sv(e)*iq-2e-6*rv(e);
     }
     if(z>bv)bv=z,from=t;
    }
    ll sum=dp[h].sum;
    dp.push_back({bv-double(sum*(rev?O[x]:pin[x]))/B,sum+(rev?pin[x]:O[x]),from,to,x,k+1});
    to=int(dp.size())-1;
   };
   add(a[i]);
   if(a[i]!=b[j])add(b[j]);
  }
 }
 for(int t=head.back();t>=0;t=dp[t].next){
  vi p;
  for(int h=t;h>0;h=dp[h].prev)p.push_back(dp[h].agent);
  if(!rev)reverse(p.begin(),p.end());
  if(order_ok(p,lo,hi,false)&&pts_of(p)>best)best=pts_of(p),ans=p;
 }
 return ans;
}

vi cross_start(const vi& start,Vlsn& bv,double until){
 double beg=elapsed(),span=until-beg;
 if(n<16||span<0.25)return late_vlsn(start,bv,until,HOT);
 vi a=anneal(start,beg+0.38*span,HOT,cf,slow);
 BASE_SEED^=0x94d049bb133111ebULL;
 vi b=anneal(start,beg+0.76*span,HOT,cf,slow);
 vi p=merge_orders(a,b,false,until),q=merge_orders(a,b,true,until);
 if(pts_of(q)>pts_of(p))p=q;
 if(elapsed()>=until)return p;
 return late_vlsn(p,bv,until,0.038);
}

struct Step {
 double value;
 int mask,last,parent;
};

void beam_window(State& s,int l,int w,double until){
 constexpr int width=128;
 double score[25][25]={},inc[25]={},out[25]={},loss[24][24];
 int need[24]={},avail[24]={},due[24]={};
 double iq=1.0/max(1.0,double(Q_SUM+s.G));
 auto ord=[&](int i){return s.ord[l+i];};
 for(int i=0;i<=w;++i){
  int a=i==w?(l>0?ord(-1):-1):ord(i);
  out[i]=NINF;
  for(int j=0;j<=w;++j){
   int b=j==w?(l+w<n?ord(w):-1):ord(j);
   if(i==j|| (a>=0&&b>=0&&!arc_ok[a*n+b]))score[i][j]=NINF;
   else score[i][j]=a<0||b<0?0:sv(a*n+b)*iq-2e-6*rv(a*n+b);
   out[i]=max(out[i],score[i][j]);
  }
 }
 for(int j=0;j<=w;++j){
  inc[j]=NINF;
  for(int i=0;i<=w;++i)inc[j]=max(inc[j],score[i][j]-out[i]);
  for(int i=0;i<=w;++i)score[i][j]-=out[i]+inc[j];
 }
 for(int i=0;i<w;++i){
  int a=ord(i);
  for(int j=0;j<w;++j){
   int b=ord(j);
   if(edge[b*n+a])need[i]|=1<<j;
   if(lo[a]<=l+j&&l+j<=hi[a])avail[j]|=1<<i;
   if(hi[a]==l+j)due[j]|=1<<i;
   loss[i][j]=double(max(0LL,O[a]*pin[b]-O[b]*pin[a]))/B;
  }
 }
 vector<Step> path{{0,0,w,-1}},cand;
 path.reserve(w*width+1);
 cand.reserve(w*width);
 int first=0,all=(1<<w)-1;
 for(int k=0;k<w;++k){
  if(elapsed()>=until)return;
  cand.clear();
  for(int h=first;h<int(path.size());++h){
   auto p=path[h];
   int rem=all^p.mask,forced=due[k]&rem;
   if(forced&(forced-1))continue;
   for(int f=(forced?forced:rem)&avail[k];f;f&=f-1){
    int x=ctz(f);
    if(need[x]&rem)continue;
    double v=p.value+score[p.last][x];
    if(k+1==w)v+=score[x][w];
    if(v<-1e200)continue;
    for(int z=rem;z;z&=z-1)v-=loss[x][ctz(z)];
    cand.push_back({v,p.mask|(1<<x),x,h});
   }
  }
  if(cand.empty())return;
  auto cmp=[](const Step& a,const Step& b){return a.value>b.value;};
  if(int(cand.size())>width){
   nth_element(cand.begin(),cand.begin()+width,cand.end(),cmp);
   cand.resize(width);
  }
  first=int(path.size());
  path.insert(path.end(),cand.begin(),cand.end());
 }
 int j=int(max_element(path.begin()+first,path.end(),[](auto& a,auto& b){return a.value<b.value;})-path.begin());
 vi p=s.ord;
 for(int i=w-1;i>=0;--i,j=path[j].parent)p[l+i]=ord(path[j].last);
 if(order_ok(p,lo,hi,false)&&pts_of(p)>val_of(s.G,s.E,s.C)+1e-13)s.build(p);
}

vi polish(vi p,double until){
 if(n<16)return improve(p,until);
 State s;s.build(p);Rng rng;
 while(elapsed()<until){
  int w=min(n,16+rng.below(9));
  beam_window(s,rng.below(n-w+1),w,until);
 }
 return s.ord;
}
