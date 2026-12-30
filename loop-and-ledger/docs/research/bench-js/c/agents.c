// ./agents <mode> <N>  modes: aos (128B guest), aos_ptr (malloc'd each, shuffled), hot (48B hot struct), soa
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <stdint.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e6+t.tv_nsec*1e-3;}
static uint32_t sd=12345;static float rnd(void){sd=sd*1664525u+1013904223u;return (sd>>8)/16777216.0f;}
#define HOT float x,y,tx,ty,speed,hunger,thirst,energy,happy,nausea;int32_t timer;int32_t state;
typedef struct{HOT}Hot; typedef struct{HOT char cold[256-48];}Guest; // cold = name, thoughts, inventory, history
#define STEP(X,Y,TX,TY,SP,HU,TH,EN,HA,NA,TI,ST) \
 if(ST!=3){float dx=TX-X,dy=TY-Y,d=sqrtf(dx*dx+dy*dy);if(d>SP){float m=SP/d;X+=dx*m;Y+=dy*m;}else{float ox=X;TX=200-TY;TY=ox;}} \
 HU+=1e-5f;if(HU>1)HU=0;TH+=2e-5f;if(TH>1)TH=0;EN-=1e-5f;if(EN<0)EN=1;NA*=0.9999f;HA+=(1-HU-TH*0.5f-NA-HA)*0.001f;if(--TI<=0){ST=(ST+1)&3;TI=600;}
#define P(p) STEP(p->x,p->y,p->tx,p->ty,p->speed,p->hunger,p->thirst,p->energy,p->happy,p->nausea,p->timer,p->state)
typedef struct{float*restrict x,*restrict y,*restrict tx,*restrict ty,*restrict sp,*restrict hu,*restrict th,*restrict en,*restrict ha,*restrict na;int32_t*restrict ti,*restrict st;}Soa;
__attribute__((noinline)) void t_aos(Guest*g,int n){for(int i=0;i<n;i++){Guest*p=g+i;P(p)}}
__attribute__((noinline)) void t_ptr(Guest**g,int n){for(int i=0;i<n;i++){Guest*p=g[i];P(p)}}
__attribute__((noinline)) void t_hot(Hot*g,int n){for(int i=0;i<n;i++){Hot*p=g+i;P(p)}}
__attribute__((noinline)) void t_soa(Soa*s,int n){float*restrict x=s->x,*restrict y=s->y,*restrict tx=s->tx,*restrict ty=s->ty,*restrict sp=s->sp,*restrict hu=s->hu,*restrict th=s->th,*restrict en=s->en,*restrict ha=s->ha,*restrict na=s->na;int32_t*restrict ti=s->ti,*restrict st=s->st;for(int i=0;i<n;i++){STEP(x[i],y[i],tx[i],ty[i],sp[i],hu[i],th[i],en[i],ha[i],na[i],ti[i],st[i])}}
#define IN(a,b) ((a>50)&(a<120)&(b>50)&(b<120))
__attribute__((noinline)) int c_aos(Guest*g,int n){int c=0;for(int i=0;i<n;i++)c+=IN(g[i].x,g[i].y);return c;}
__attribute__((noinline)) int c_ptr(Guest**g,int n){int c=0;for(int i=0;i<n;i++)c+=IN(g[i]->x,g[i]->y);return c;}
__attribute__((noinline)) int c_hot(Hot*g,int n){int c=0;for(int i=0;i<n;i++)c+=IN(g[i].x,g[i].y);return c;}
__attribute__((noinline)) int c_soa(const float*x,const float*y,int n){int c=0;for(int i=0;i<n;i++)c+=IN(x[i],y[i]);return c;}
static int cmp(const void*a,const void*b){double x=*(double*)a,y=*(double*)b;return x<y?-1:x>y;}
int main(int c,char**v){const char*m=v[1];int N=atoi(v[2]);Hot*H=malloc(N*sizeof*H);for(int i=0;i<N;i++){Hot*h=H+i;h->x=rnd()*200;h->y=rnd()*200;h->tx=rnd()*200;h->ty=rnd()*200;h->speed=.01f+rnd()*.02f;h->hunger=rnd();h->thirst=rnd();h->energy=rnd();h->happy=rnd();h->nausea=rnd()*.5f;h->state=(int)(rnd()*4);h->timer=1+(int)(rnd()*599);}
 Guest*G=0;Guest**Q=0;Soa S;int k=0;
 if(!strcmp(m,"aos")){k=0;G=calloc(N,sizeof*G);for(int i=0;i<N;i++)memcpy(G+i,H+i,sizeof(Hot));}
 else if(!strcmp(m,"aos_ptr")){k=1;Q=malloc(N*sizeof*Q);for(int i=0;i<N;i++){Q[i]=calloc(1,sizeof(Guest));void*junk=malloc(100+rand()%900);(void)junk;memcpy(Q[i],H+i,sizeof(Hot));}for(int i=N-1;i>0;i--){int j=rand()%(i+1);Guest*t=Q[i];Q[i]=Q[j];Q[j]=t;}}
 else if(!strcmp(m,"hot"))k=2; else{k=3;float**f=(float**)&S;for(int j=0;j<12;j++){f[j]=aligned_alloc(64,(N*4+63)/64*64);for(int i=0;i<N;i++)memcpy(&f[j][i],(char*)(H+i)+4*(j),4);}}
 enum{R=4001};static double a[R],b[R];int sink=0;
 for(int r=-1000;r<R;r++){double t0=now();if(k==0)t_aos(G,N);else if(k==1)t_ptr(Q,N);else if(k==2)t_hot(H,N);else t_soa(&S,N);double t1=now();if(r>=0)a[r]=t1-t0;}
 for(int r=0;r<R;r++){double t0=now();sink+=k==0?c_aos(G,N):k==1?c_ptr(Q,N):k==2?c_hot(H,N):c_soa(S.x,S.y,N);b[r]=now()-t0;}
 double s=0;for(int i=0;i<N;i++)s+=k==0?G[i].x+G[i].happy:k==1?Q[i]->x+Q[i]->happy:k==2?H[i].x+H[i].happy:S.x[i]+S.ha[i];
 qsort(a,R,8,cmp);qsort(b,R,8,cmp);printf("%.3f %.3f %.3f %.1f %d\n",a[R/2],a[R*99/100],b[R/2],s,sink);}
