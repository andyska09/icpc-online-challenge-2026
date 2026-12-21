struct Placement{int pos=-1;ll c=0,g=0,e=0;};

Placement fit(const State& s,int hole,int src,int len,int low,int high,double iq,double ib){
 const auto& o=s.ord;
 low=max(low,s.prv(s.shi[len-1],s.ahi[len-1],hole-1)+1);
 high=min(high,s.nxt(s.slo[len-1],s.alo[len-1],hole+len)-len);
 for(int t=0;t<len;++t){
  int x=o[src+t];
  low=max(low,lo[x]-t),high=min(high,hi[x]-t);
  if(hole<src){
   for(int a:pred[x]){
    int h=s.pos[a];
    if(h>=src)continue;
    if(h>=hole&&h<hole+len)return {};
    low=max(low,h+1-(h>=hole?len:0));
   }
  }else{
   for(int a:succ[x]){
    int h=s.pos[a];
    if(h<src+len)continue;
    if(h>=hole&&h<hole+len)return {};
    high=min(high,h-(h>=hole?len:0));
   }
  }
  if(low>high)return {};
 }
 ll ol=s.po[src+len]-s.po[src],pl=s.pp[src+len]-s.pp[src];
 auto inserted=[&](int p,int block){
  int l=p-1+(p>hole?len:0),r=p+(p>=hole?len:0);
  Placement d;d.pos=p;
  auto edge_score=[&](int a,int b,int sign){
   int e=o[a]*n+o[b];
   d.g+=sign*sv(e),d.e+=sign*rv(e);
  };
  if(l>=0)edge_score(l,block,1);
  if(r<n)edge_score(block+len-1,r,1);
  if(l>=0&&r<n)edge_score(l,r,-1);
  return d;
 };
 Placement best,old=inserted(hole,hole);
 double val=NINF;
 for(int p=low;p<=high;++p){
  Placement d=inserted(p,src);
  int k=p>hole?len:0;
  d.c=(s.po[p+k]-s.po[hole+k])*pl-(s.pp[p+k]-s.pp[hole+k])*ol;
  d.g-=old.g,d.e-=old.e;
  double v=d.g*iq-2e-6*d.e-d.c*ib;
  if(v>val)best=d,val=v;
 }
 return best;
}

bool exchange_blocks(State& s,int i,int j,int len,double iq,double ib,double target){
 if(i<0||i+len>=j||j+len>n)return false;
 int mid=(i+len+j)/2;
 Placement a=fit(s,i,j,len,max(0,i-24),min(mid-len,i+24),iq,ib);
 if(a.pos<0)return false;
 Placement b=fit(s,j,i,len,max(mid+1,j-24),min(n-len,j+24),iq,ib);
 if(b.pos<0)return false;
 ll c=s.C+swb_c(s,i,j,len)+a.c+b.c,g=s.G+a.g+b.g,e=s.E+a.e+b.e;
 if(c>B||val_of(g,e,c)<target)return false;
 for(int t=0;t<len;++t)swap(s.ord[i+t],s.ord[j+t]);
 auto shift=[&](int from,int to){
  if(to<from)rotb(s.ord,to,from-1,from+len-1);
  if(to>from)rotb(s.ord,from,from+len-1,to+len-1);
 };
 shift(i,a.pos),shift(j,b.pos);
 s.refresh(min(i,a.pos),max(j,b.pos)+len-1);
 s.C=c,s.G=g,s.E=e;
 return true;
}
