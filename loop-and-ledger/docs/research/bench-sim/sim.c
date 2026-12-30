// gcc -O2 -o sim sim.c -lm ; ./sim path N open|paths   |   ./sim tick N guests mode
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#define INF 0xffff
#define D 50
#define NEEDS 6
static double us(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e6+t.tv_nsec/1e3;}
static uint32_t sd=2463534242u;static inline uint32_t xr(void){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return sd;}
static inline float rf(void){return (xr()>>8)*(1.f/16777216.f);}
static int cmp(const void*a,const void*b){double x=*(double*)a,y=*(double*)b;return x<y?-1:x>y;}
static double pc(double*a,int n,double p){qsort(a,n,sizeof*a,cmp);int i=(int)(n*p);return a[i<n?i:n-1];}
static int N,S,n,nc;static uint8_t*walk,*cost;static int32_t*cells,*Q;
static void setc(int x,int y){if(x>0&&y>0&&x<=N&&y<=N)walk[y*S+x]=1;}
static void park(int open){S=N+2;n=S*S;walk=calloc(n,1);cost=calloc(n,1);cells=malloc(4*n);Q=malloc(16*n);
 if(open){for(int y=1;y<=N;y++)for(int x=1;x<=N;x++)walk[y*S+x]=1;}
 else{int xs[64],ys[64],a=0,b=0;for(int p=2;p<N;p+=4+xr()%4)xs[a++]=p;for(int p=2;p<N;p+=4+xr()%4)ys[b++]=p;
  for(int j=0;j<b;j++)for(int i=0;i+1<a;i++)if(rf()<.85f)for(int x=xs[i];x<=xs[i+1];x++)setc(x,ys[j]);
  for(int i=0;i<a;i++)for(int j=0;j+1<b;j++)if(rf()<.85f)for(int y=ys[j];y<=ys[j+1];y++)setc(xs[i],y);
  for(int k=0;k<N/12;k++){int cx=xs[xr()%a],cy=ys[xr()%b];for(int y=-2;y<=2;y++)for(int x=-2;x<=2;x++)setc(cx+x,cy+y);}
  int32_t*lab=calloc(n,4);int best=0,bl=0,c=0,dd[4]={1,-1,S,-S};
  for(int s=0;s<n;s++)if(walk[s]&&!lab[s]){int h=0,t=0;c++;Q[t++]=s;lab[s]=c;while(h<t){int u=Q[h++];for(int i=0;i<4;i++){int v=u+dd[i];if(walk[v]&&!lab[v]){lab[v]=c;Q[t++]=v;}}}if(t>best){best=t;bl=c;}}
  for(int s=0;s<n;s++)if(lab[s]!=bl)walk[s]=0;free(lab);}
 for(int i=0;i<n;i++)if(walk[i]){cells[nc++]=i;cost[i]=rf()<.15f?3:rf()<.3f?2:1;}}
static int bfs(int g,uint16_t*restrict d){memset(d,255,2*n);int h=0,t=0;d[g]=0;Q[t++]=g;const int dd[4]={1,-1,S,-S};
 while(h<t){int c=Q[h++];uint16_t nd=d[c]+1;for(int i=0;i<4;i++){int v=c+dd[i];if(walk[v]&&d[v]==INF){d[v]=nd;Q[t++]=v;}}}return t;}
static void dirs(const uint16_t*d,uint8_t*o){memset(o,255,n);for(int i=0;i<nc;i++){int c=cells[i];if(!walk[c]||d[c]==INF||d[c]==0)continue;int e=d[c]-1;o[c]=d[c+1]==e?0:d[c-1]==e?1:d[c+S]==e?2:3;}}
typedef struct{int k,v;}HE;static HE*H;static int hn;
static inline void hpush(int k,int v){int i=hn++;while(i){int p=(i-1)>>1;if(H[p].k<=k)break;H[i]=H[p];i=p;}H[i]=(HE){k,v};}
static inline HE hpop(void){HE r=H[0],l=H[--hn];int i=0;for(;;){int c=2*i+1;if(c>=hn)break;if(c+1<hn&&H[c+1].k<H[c].k)c++;if(H[c].k>=l.k)break;H[i]=H[c];i=c;}H[i]=l;return r;}
static void dijk(int g,uint16_t*d){memset(d,255,2*n);hn=0;d[g]=0;hpush(0,g);const int dd[4]={1,-1,S,-S};while(hn){HE e=hpop();if(e.k>d[e.v])continue;int nd=e.k+cost[e.v];for(int i=0;i<4;i++){int v=e.v+dd[i];if(cost[v]&&nd<d[v]){d[v]=nd;hpush(nd,v);}}}}
static int32_t*BK[4];static void dial(int g,uint16_t*d){memset(d,255,2*n);int L[4]={0},left=1;const int dd[4]={1,-1,S,-S};d[g]=0;BK[0][L[0]++]=g;
 for(int k=0;left;k++){int b=k&3;while(L[b]){int c=BK[b][--L[b]];left--;if(d[c]!=k)continue;int nd=k+cost[c];for(int i=0;i<4;i++){int v=c+dd[i];if(cost[v]&&nd<d[v]){d[v]=nd;BK[nd&3][L[nd&3]++]=v;left++;}}}}}
static int32_t*G_,*par;static uint32_t*st,*cl,aid;static long expn;
static int astar(int s,int t,int32_t*out){aid++;hn=0;int tx=t%S,ty=t/S;const int dd[4]={1,-1,S,-S};G_[s]=0;st[s]=aid;par[s]=-1;hpush(0,s);
 while(hn){int c=hpop().v;if(cl[c]==aid)continue;cl[c]=aid;expn++;if(c==t){int l=0;for(int p=c;p!=-1;p=par[p])out[l++]=p;return l;}int ng=G_[c]+1;
  for(int i=0;i<4;i++){int v=c+dd[i];if(!walk[v]||cl[v]==aid)continue;if(st[v]!=aid||ng<G_[v]){st[v]=aid;G_[v]=ng;par[v]=c;int h=abs(v%S-tx)+abs(v/S-ty);hpush(((ng+h)<<10)+h,v);}}}return 0;}
static int ins(uint16_t*d,int c){const int dd[4]={1,-1,S,-S};int h=0,t=0,b=INF;for(int i=0;i<4;i++)if(walk[c+dd[i]]&&d[c+dd[i]]<b)b=d[c+dd[i]];if(b==INF){d[c]=INF;return 0;}d[c]=b+1;Q[t++]=c;
 while(h<t){int u=Q[h++],nd=d[u]+1;for(int i=0;i<4;i++){int v=u+dd[i];if(walk[v]&&d[v]>nd){d[v]=nd;Q[t++]=v;}}}return t;}
static int32_t*aff;static uint8_t*mk;
static int rem(uint16_t*d,int c){const int dd[4]={1,-1,S,-S};int h=0,t=0,na=0,old=d[c];d[c]=INF;for(int i=0;i<4;i++){int v=c+dd[i];if(walk[v]&&d[v]==old+1)Q[t++]=v;}
 while(h<t){int u=Q[h++];if(mk[u])continue;int du=d[u],sup=0;for(int i=0;i<4;i++){int v=u+dd[i];if(walk[v]&&!mk[v]&&d[v]==du-1){sup=1;break;}}if(sup)continue;mk[u]=1;aff[na++]=u;for(int i=0;i<4;i++){int v=u+dd[i];if(walk[v]&&!mk[v]&&d[v]==du+1)Q[t++]=v;}}
 hn=0;for(int i=0;i<na;i++){int u=aff[i],b=INF;for(int k=0;k<4;k++){int v=u+dd[k];if(walk[v]&&!mk[v]&&d[v]<b)b=d[v];}d[u]=b==INF?INF:b+1;if(b!=INF)hpush(b+1,u);}
 for(int i=0;i<na;i++)mk[aff[i]]=0;while(hn){HE e=hpop();if(e.k>d[e.v])continue;for(int i=0;i<4;i++){int v=e.v+dd[i];if(walk[v]&&d[v]>e.k+1){d[v]=e.k+1;hpush(e.k+1,v);}}}return na;}
#define REP 21
#define BENCH(name,inner,code) do{double a_[REP];for(int r_=-3;r_<REP;r_++){double t_=us();code;if(r_>=0)a_[r_]=(us()-t_)/(inner);}double m_=pc(a_,REP,.5);printf("%-34s %8.2f us (min %.2f, max %.2f)\n",name,m_,a_[0],a_[REP-1]);}while(0)
int main(int c,char**v){N=atoi(v[2]);int tick=!strcmp(v[1],"tick");park(!tick&&!strcmp(v[3],"open"));
 H=malloc(8*n*8);G_=malloc(4*n);par=malloc(4*n);st=calloc(n,4);cl=calloc(n,4);aff=malloc(4*n);mk=calloc(n,1);for(int i=0;i<4;i++)BK[i]=malloc(8*n);int32_t*out=malloc(4*n);
 int goals[D];uint16_t*M=malloc(2*n*D),*T=malloc(2*n),*T2=malloc(2*n);uint8_t*DI=malloc(n*D);for(int k=0;k<D;k++){goals[k]=cells[xr()%nc];bfs(goals[k],M+k*n);dirs(M+k*n,DI+k*n);}
 if(!tick){printf("\n== %dx%d %s: %d walkable\n",N,N,v[3],nc);
  BENCH("BFS distance map",500,for(int j=0;j<10;j++)for(int k=0;k<D;k++)bfs(goals[k],T));
  BENCH("BFS + direction bytes",500,for(int j=0;j<10;j++)for(int k=0;k<D;k++){bfs(goals[k],T);dirs(T,DI+k*n);});
  BENCH("Dijkstra binary heap, costs 1-3",50,for(int k=0;k<D;k++)dijk(goals[k],T));
  BENCH("Dijkstra bucket queue, costs 1-3",50,for(int k=0;k<D;k++)dial(goals[k],T));
  int bad=0;for(int k=0;k<D;k++){dijk(goals[k],T);dial(goals[k],T2);bad+=!!memcmp(T,T2,2*n);}
  enum{K=5000};static int ss[K],gi[K];for(int i=0;i<K;i++){ss[i]=cells[xr()%nc];gi[i]=xr()%D;}
  long len=0;BENCH("A* per agent",K,for(int i=0;i<K;i++)len+=astar(ss[i],goals[gi[i]],out));
  expn=0;len=0;for(int i=0;i<K;i++){int l=astar(ss[i],goals[gi[i]],out);len+=l;bad+=(l-1!=M[gi[i]*n+ss[i]]);}printf("  A* mean path %.0f, mean expanded %.0f\n",(double)len/K,(double)expn/K);
  enum{E=400};static double tr[E],ta[E],tf[E],na[E];double ma=0;for(int e=0;e<E;e++){int x;for(;;){x=cells[xr()%nc];int g=0;for(int k=0;k<D;k++)g|=goals[k]==x;if(!g)break;}
   walk[x]=0;double t=us();long s=0;for(int k=0;k<D;k++)s+=rem(M+k*n,x);tr[e]=us()-t;na[e]=(double)s/D;ma+=na[e]/E;for(int k=0;k<D;k+=7){bfs(goals[k],T);bad+=!!memcmp(T,M+k*n,2*n);}
   walk[x]=1;t=us();for(int k=0;k<D;k++)ins(M+k*n,x);ta[e]=us()-t;for(int k=0;k<D;k+=7){bfs(goals[k],T);bad+=!!memcmp(T,M+k*n,2*n);}
   t=us();for(int k=0;k<D;k++)bfs(goals[k],T);tf[e]=us()-t;}
  double r5=pc(tr,E,.5),a5=pc(ta,E,.5);printf("One edit, 50 maps: remove med %.0f p95 %.0f max %.0f us (affected/map med %.1f mean %.1f); add med %.0f p95 %.0f max %.0f us; full rebuild med %.0f us; mismatches %d\n",r5,tr[(int)(E*.95)],tr[E-1],pc(na,E,.5),ma,a5,ta[(int)(E*.95)],ta[E-1],pc(tf,E,.5),bad);return 0;}
 int G=atoi(v[3]);char*m=v[4];uint16_t*CD=malloc(2*n*D);for(int x=0;x<n;x++)for(int k=0;k<D;k++)CD[x*D+k]=M[k*n+x];
 static uint8_t type[D];static float price[D],qual[D],wait_[D];for(int k=0;k<D;k++){type[k]=xr()%NEEDS;price[k]=rf()*10;qual[k]=rf();wait_[k]=rf()*20;}
 int step[4]={1,-1,S,-S};int32_t*ce=malloc(4*G),*nx=malloc(4*G),*lk=malloc(4*G),*hd=malloc(4*n);float*pr=malloc(4*G),*sp=malloc(4*G),*mo=malloc(4*G),*px=malloc(4*G),*py=malloc(4*G),*nd=malloc(4*G*NEEDS);uint8_t*go=malloc(G);uint16_t*oc=calloc(n,2);uint8_t *X=malloc(n),*Y=malloc(n);for(int i=0;i<n;i++){X[i]=i%S;Y[i]=i/S;}
 for(int i=0;i<G;i++){ce[i]=nx[i]=cells[xr()%nc];oc[ce[i]]++;pr[i]=rf();sp[i]=.03f+.03f*rf();go[i]=xr()%D;mo[i]=20+80*rf();for(int k=0;k<NEEDS;k++)nd[i*NEEDS+k]=rf();}
 int every=!strcmp(m,"moveonly")?0:!strcmp(m,"decideall")?1:!strcmp(m,"stag16")?16:64,burst=!strcmp(m,"burst64"),sep=!!strstr(m,"sep"),as=!!strstr(m,"astar");
 enum{W=1000,R=4096};static double a[R];double tot=0;for(int t=0;t<W+R;t++){double t0=us();
  for(int i=0;i<G;i++){float p=pr[i]+sp[i];if(p>=1){p-=1;int x=nx[i];oc[ce[i]]--;oc[x]++;ce[i]=x;int d=DI[go[i]*n+x];if(d==255){nd[i*NEEDS+type[go[i]]]=0;go[i]=xr()%D;}else nx[i]=x+step[d];}pr[i]=p;int x=ce[i],e=nx[i];px[i]=X[x]+(X[e]-X[x])*p;py[i]=Y[x]+(Y[e]-Y[x])*p;}
  if(every&&(!burst||t%64==0)){int k0=burst?1:every;for(int i=burst?0:t%every;i<G;i+=k0){float*q=nd+i*NEEDS;for(int k=0;k<NEEDS;k++){float z=q[k]+.0005f*every*(k+1);q[k]=z>1?0:z;}
    uint16_t*b=CD+ce[i]*D;float mm=mo[i],best=-1e9f;int bk=0;for(int k=0;k<D;k++){if(price[k]>mm)continue;float s=q[type[k]]*10+qual[k]*3-b[k]*.05f-wait_[k]*.1f+rf();if(s>best){best=s;bk=k;}}go[i]=bk;if(as)expn+=astar(ce[i],goals[bk],out);}}
  if(sep){memset(hd,255,4*n);for(int i=0;i<G;i++){lk[i]=hd[ce[i]];hd[ce[i]]=i;}for(int i=0;i<G;i++){float ax=0,ay=0;int q=0;for(int j=lk[i];j!=-1&&q<8;j=lk[j],q++){float dx=px[i]-px[j],dy=py[i]-py[j],r2=dx*dx+dy*dy+1e-4f;if(r2<.04f){float w=.002f/r2;ax+=dx*w;ay+=dy*w;}}px[i]+=ax;py[i]+=ay;}}
  if(t>=W){a[t-W]=us()-t0;tot+=a[t-W];}}
 float chk=0;for(int i=0;i<G;i++)chk+=px[i]+py[i];double md=pc(a,R,.5);printf("%.2f %.2f %.2f %g\n",md,tot/R,a[(int)(R*.99)],chk);return 0;}
