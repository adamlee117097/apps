// Original procedurally generated isometric scene. CPU-only renderer benchmark.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#include <pthread.h>
#include <immintrin.h>
typedef uint32_t u32; typedef uint8_t u8; typedef uint16_t u16;
#define PAD 80
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec*1e-6;}
static u32 seed; static double rnd(void){seed=seed*1664525u+1013904223u;return (seed>>8)/16777216.0;}
typedef struct{int w,h,st;u8*r8;u32*r32;u8*p8;u32*p32;u16*rl;u32*rowp,*rowt;}Spr; // raw (stride padded to 16) + RLE with per-row index
static Spr S[128];static int nS;static u32 pal[256] __attribute__((aligned(64)));
static u8 tmp[64*64];
static int fin(int w,int h){Spr*s=&S[nS];s->w=w;s->h=h;s->st=(w+15)&~15;s->r8=aligned_alloc(64,(s->st*h+127)&~63);memset(s->r8,0,s->st*h);s->r32=aligned_alloc(64,(s->st*h*4+127)&~63);memset(s->r32,0,s->st*h*4);
  s->p8=malloc(w*h+16);s->p32=malloc(w*h*4+64);s->rl=malloc((w+2)*h*4);s->rowp=malloc(h*4+4);s->rowt=malloc(h*4+4);int np=0,nt=0;
  for(int y=0;y<h;y++){s->rowp[y]=np;s->rowt[y]=nt;int ni=nt++,n=0,x=0,last=0;for(int i=0;i<w;i++){u8 c=tmp[y*w+i];s->r8[y*s->st+i]=c;s->r32[y*s->st+i]=c?pal[c]:0;}
    while(x<w){while(x<w&&!tmp[y*w+x])x++;if(x>=w)break;int b=x;while(x<w&&tmp[y*w+x]){s->p8[np]=tmp[y*w+x];s->p32[np++]=pal[tmp[y*w+x]];x++;}s->rl[nt++]=b-last;s->rl[nt++]=x-b;last=x;n++;}s->rl[ni]=n;}
  return nS++;}
static void art(void){static const u8 C[16][3]={{90,160,60},{120,180,80},{150,110,70},{200,60,60},{60,90,200},{220,190,60},{160,80,180},{240,200,170},{70,70,80},{60,120,40},{40,100,50},{180,180,190},{240,130,50},{60,180,180},{230,230,230},{110,80,50}};
  seed=7;for(int i=1;i<256;i++){double l=.35+.65*(i&15)/15;const u8*c=C[i>>4];pal[i]=0xFF000000u|((u32)(c[0]*l)<<16)|((u32)(c[1]*l)<<8)|(u32)(c[2]*l);}
  for(int k=0;k<8;k++){for(int y=0;y<32;y++)for(int x=0;x<64;x++){int m=y<16?y:31-y,hf=2*(m+1);tmp[y*64+x]=x>=32-hf&&x<32+hf?((k&1)<<4)+6+(int)(rnd()*5):0;}fin(64,32);}
  for(int k=0;k<8;k++){for(int y=0;y<64;y++)for(int x=0;x<48;x++){u8 c=0;if(y>50){if(abs(x-24)<4)c=0xF5+(int)(rnd()*6);}else{double dx=(x-24)/22.,dy=(y-27)/26.,d=dx*dx+dy*dy;if(d<.75+.25*rnd())c=0x94+((k&1)<<4)+(int)(rnd()*9);}tmp[y*48+x]=c;}fin(48,64);}
  static const u8 G[8]={0x30,0x40,0x50,0x60,0xC0,0xD0,0xE0,0xB0};
  for(int k=0;k<64;k++){for(int y=0;y<20;y++)for(int x=0;x<12;x++){double dx=x-5.5,c=0;if(y<6)c=dx*dx+(y-3)*(y-3)<9?0x78+(x&3):0;else if(y<13)c=fabs(dx)<(y==6?3:4.6)?G[k>>3]+6+((x+y)&7):0;else{double o=sin((k&7)/8.*6.283)*2.5*(y-12)/7;c=fabs(dx-2+o)<1.6||fabs(dx+2-o)<1.6?0x43+(x&3):0;}tmp[y*12+x]=(u8)c;}fin(12,20);}
}
static int W,H,SW,SH,NG,NGr,NSc,TOT;static u32*fb32,*bg32,*out;static u8*fb8,*bg8;
static int*gr;static int*sp,*X,*Y,*ft,*ord,*cnt,*pX,*pY;static float*gx,*gy,*vx,*vy;static u8*gk;static int fr;
static void*al(size_t n){void*p=aligned_alloc(64,(n+63)&~(size_t)63);memset(p,0,(n+63)&~(size_t)63);return p;}
static void setup(int w,int h,int ng){W=w;H=h;NG=ng;SW=W+2*PAD;SH=H+2*PAD;size_t N=(size_t)SW*SH;fb32=al(N*4);bg32=al(N*4);out=al((size_t)W*H*4);fb8=al(N);bg8=al(N);
  seed=42;gr=al(12*40000);NGr=0;for(int r=-1;r*16<H+16;r++)for(int c=-1;c*64<W+64;c++){gr[NGr*3]=(int)(rnd()*8);gr[NGr*3+1]=PAD+c*64+(r&1?32:0);gr[NGr*3+2]=PAD+r*16-16;NGr++;}
  int m=ng+20000;sp=al(m*4);X=al(m*4);Y=al(m*4);ft=al(m*4);ord=al(m*4);cnt=al((H+2)*4);pX=al(m*4);pY=al(m*4);gx=al(ng*4);gy=al(ng*4);vx=al(ng*4);vy=al(ng*4);gk=al(ng);
  NSc=0;for(int r=0;r*16<H;r++)for(int c=0;c*64<W;c++)if(rnd()<.2){int i=NSc++;sp[i]=8+(int)(rnd()*8);X[i]=PAD+c*64+(r&1?32:0)-16;Y[i]=PAD+r*16-56;ft[i]=r*16+8<H?r*16+8:H-1;}
  for(int i=0;i<ng;i++){gx[i]=rnd()*(W-1);gy[i]=rnd()*(H-1);int a=(int)(rnd()*4);vx[i]=a&1?.8f:-.8f;vy[i]=a&2?.4f:-.4f;gk[i]=(int)(rnd()*8)*8;}TOT=NSc+ng;fr=0;}
static void step(void){fr++;memcpy(pX,X,TOT*4);memcpy(pY,Y,TOT*4);for(int i=0;i<NG;i++){float x=gx[i]+vx[i],y=gy[i]+vy[i];if(x<0||x>=W){vx[i]=-vx[i];x=gx[i];}if(y<0||y>=H){vy[i]=-vy[i];y=gy[i];}gx[i]=x;gy[i]=y;int j=NSc+i;sp[j]=16+gk[i]+(((fr>>2)+i)&7);X[j]=PAD+(int)x-6;Y[j]=PAD+(int)y-19;ft[j]=(int)y;}
  memset(cnt,0,(H+2)*4);for(int i=0;i<TOT;i++)cnt[ft[i]+1]++;for(int y=1;y<=H;y++)cnt[y]+=cnt[y-1];for(int i=0;i<TOT;i++)ord[cnt[ft[i]]++]=i;}
// blitters: clipped vertically to [y0,y1) in padded coords; horizontal handled by PAD guard border
#define CLIP int j=y<y0?y0-y:0,h=y+s->h>y1?y1-y:s->h
__attribute__((noinline)) static void key32(const Spr*s,int x,int y,int y0,int y1){CLIP;for(;j<h;j++){const u32*p=s->r32+j*s->st;u32*d=fb32+(size_t)(y+j)*SW+x;for(int i=0;i<s->w;i++)if(p[i])d[i]=p[i];}}
__attribute__((noinline)) static void key8(const Spr*s,int x,int y,int y0,int y1){CLIP;for(;j<h;j++){const u8*p=s->r8+j*s->st;u8*d=fb8+(size_t)(y+j)*SW+x;for(int i=0;i<s->w;i++)if(p[i])d[i]=p[i];}}
#ifdef __AVX2__
__attribute__((noinline)) static void simd32(const Spr*s,int x,int y,int y0,int y1){CLIP;for(;j<h;j++){const u32*p=s->r32+j*s->st;u32*d=fb32+(size_t)(y+j)*SW+x;for(int i=0;i<s->w;i+=8){__m256i a=_mm256_load_si256((void*)(p+i)),m=_mm256_cmpeq_epi32(a,_mm256_setzero_si256());_mm256_storeu_si256((void*)(d+i),_mm256_blendv_epi8(a,_mm256_loadu_si256((void*)(d+i)),m));}}}
#else
__attribute__((noinline)) static void simd32(const Spr*s,int x,int y,int y0,int y1){CLIP;for(;j<h;j++){const u32*p=s->r32+j*s->st;u32*d=fb32+(size_t)(y+j)*SW+x;for(int i=0;i<s->w;i+=4){__m128i a=_mm_load_si128((void*)(p+i)),m=_mm_cmpeq_epi32(a,_mm_setzero_si128());_mm_storeu_si128((void*)(d+i),_mm_or_si128(a,_mm_and_si128(m,_mm_loadu_si128((void*)(d+i)))));}}}
#endif
__attribute__((noinline)) static void simd8(const Spr*s,int x,int y,int y0,int y1){CLIP;for(;j<h;j++){const u8*p=s->r8+j*s->st;u8*d=fb8+(size_t)(y+j)*SW+x;for(int i=0;i<s->w;i+=16){__m128i a=_mm_load_si128((void*)(p+i)),m=_mm_cmpeq_epi8(a,_mm_setzero_si128());_mm_storeu_si128((void*)(d+i),_mm_or_si128(a,_mm_and_si128(m,_mm_loadu_si128((void*)(d+i)))));}}}
#define RLE(NAME,T,FB,PX) __attribute__((noinline)) static void NAME(const Spr*s,int x,int y,int y0,int y1){CLIP;if(j>=h)return;const T*p=s->PX+s->rowp[j];const u16*t=s->rl+s->rowt[j];for(;j<h;j++){T*d=FB+(size_t)(y+j)*SW+x;for(int n=*t++;n>0;n--){d+=*t++;int l=*t++;for(int i=0;i<l;i++)d[i]=p[i];d+=l;p+=l;}}}
RLE(rle32,u32,fb32,p32) RLE(rle8,u8,fb8,p8)
typedef void(*Blit)(const Spr*,int,int,int,int);
static void ground(Blit f,int y0,int y1){for(int i=0;i<NGr;i++){int y=gr[i*3+2];if(y<y1&&y+32>y0)f(&S[gr[i*3]],gr[i*3+1],y,y0,y1);}}
static void objs(Blit f,int y0,int y1){for(int i=0;i<TOT;i++){int j=ord[i];const Spr*s=&S[sp[j]];if(Y[j]<y1&&Y[j]+s->h>y0)f(s,X[j],Y[j],y0,y1);}}
__attribute__((noinline)) static void expand(int y0,int y1){for(int y=y0;y<y1;y++){const u8*p=fb8+(size_t)y*SW+PAD;u32*d=out+(size_t)(y-PAD)*W;int x=0;
#ifdef __AVX2__
  for(;x+8<=W;x+=8)_mm256_storeu_si256((void*)(d+x),_mm256_i32gather_epi32((int*)pal,_mm256_cvtepu8_epi32(_mm_loadl_epi64((void*)(p+x))),4));
#endif
  for(;x<W;x++)d[x]=pal[p[x]];}}
enum{K32,V32,R32,K8,V8,R8,C32,C8,NM};static const char*NAME[]={"32-bit scalar key test","32-bit SIMD mask","32-bit RLE spans","8-bit scalar key test + palette","8-bit SSE2 mask + palette","8-bit RLE spans + palette","cached ground + 32-bit RLE","cached ground + 8-bit SSE2 + palette"};
static void cp(void*d,const void*s,int b,int y0,int y1){memcpy((char*)d+(size_t)y0*SW*b,(const char*)s+(size_t)y0*SW*b,(size_t)(y1-y0)*SW*b);}
static void draw(int m,int a,int b){a+=PAD;b+=PAD;switch(m){case K32:ground(key32,a,b);objs(key32,a,b);break;case V32:ground(simd32,a,b);objs(simd32,a,b);break;case R32:ground(rle32,a,b);objs(rle32,a,b);break;
  case K8:ground(key8,a,b);objs(key8,a,b);expand(a,b);break;case V8:ground(simd8,a,b);objs(simd8,a,b);expand(a,b);break;case R8:ground(rle8,a,b);objs(rle8,a,b);expand(a,b);break;
  case C32:cp(fb32,bg32,4,a,b);objs(rle32,a,b);break;case C8:cp(fb8,bg8,1,a,b);objs(simd8,a,b);expand(a,b);break;}}
// dirty 32px cells merged into horizontal runs; correct clipping in x and y
static u8 cell[128*128];static double dfrac;
static void mark(int x,int y){x-=PAD;y-=PAD;int a=x>>5,b=(x+11)>>5,c=y>>5,e=(y+19)>>5,CW=(W+31)>>5,CH=(H+31)>>5;if(a<0)a=0;if(c<0)c=0;if(b>=CW)b=CW-1;if(e>=CH)e=CH-1;for(;c<=e;c++)for(int i=a;i<=b;i++)cell[c*CW+i]=1;}
static void rleclip(const Spr*s,int x,int y,int x0,int y0,int x1,int y1){CLIP;for(;j<h;j++){const u32*p=s->p32+s->rowp[j];const u16*t=s->rl+s->rowt[j];int q=x;u32*row=fb32+(size_t)(y+j)*SW;for(int n=*t++;n>0;n--){q+=*t++;int l=*t++;int a=q<x0?x0-q:0,b=q+l>x1?x1-q:l;for(int i=a;i<b;i++)row[q+i]=p[i];q+=l;p+=l;}}}
static void dirty(void){int CW=(W+31)>>5,CH=(H+31)>>5,nc=0;memset(cell,0,CW*CH);for(int i=NSc;i<TOT;i++){mark(pX[i],pY[i]);mark(X[i],Y[i]);}
  for(int j=0;j<CH;j++)for(int i=0;i<CW;i++)if(cell[j*CW+i]){int b=i;while(i<CW&&cell[j*CW+i])i++,nc++;int x0=b*32+PAD,x1=(i*32<W?i*32:W)+PAD,ry0=j*32,ry1=ry0+32<H?ry0+32:H,y0=ry0+PAD,y1=ry1+PAD;
    for(int y=y0;y<y1;y++)memcpy(fb32+(size_t)y*SW+x0,bg32+(size_t)y*SW+x0,(x1-x0)*4);
    int f1=ry1+64<H?ry1+64:H;for(int k=ry0>1?cnt[ry0-2]:0,e=cnt[f1-1];k<e;k++){int o=ord[k];const Spr*s=&S[sp[o]];if(X[o]<x1&&X[o]+s->w>x0&&Y[o]<y1&&Y[o]+s->h>y0)rleclip(s,X[o],Y[o],x0,y0,x1,y1);}}
  dfrac=nc/(double)(CW*CH);}
// persistent worker pool, one band each
static int NT=1,job;static pthread_barrier_t b0,b1;static void*wk(void*a){long t=(long)a;for(;;){pthread_barrier_wait(&b0);if(job<0)return 0;draw(job,H*t/NT,H*(t+1)/NT);pthread_barrier_wait(&b1);}}
static u32 hash(u32*p,int st){u32 h=0;for(int y=0;y<H;y++)for(int x=0;x<W;x++)h=(h^p[(size_t)y*st+x])*16777619u+x;return h;}
static int cmp(const void*a,const void*b){double d=*(double*)a-*(double*)b;return(d>0)-(d<0);}
int main(int c,char**v){int REP=c>1?atoi(v[1]):7,FR=20;art();
#ifdef __AVX2__
  puts("BUILD avx2");
#else
  puts("BUILD baseline sse2");
#endif
  int RS[][2]={{1280,720},{1920,1080},{2560,1440}},GS[]={300,1000,5000,10000};
  for(int r=0;r<3;r++)for(int g=0;g<4;g++){setup(RS[r][0],RS[r][1],GS[g]);ground(rle32,PAD,PAD+H);memcpy(bg32,fb32,(size_t)SW*SH*4);ground(rle8,PAD,PAD+H);memcpy(bg8,fb8,(size_t)SW*SH);
    u32*org=fb32+(size_t)PAD*SW+PAD;step();draw(C32,0,H);step();dirty();u32 ref=hash(org,SW);
    for(int m=0;m<NM;m++){draw(m,0,H);u32 q=(m>=K8&&m<=R8)||m==C8?hash(out,W):hash(org,SW);if(q!=ref)printf("MISMATCH %s\n",NAME[m]);}
    if(r==0&&g==2){FILE*f=fopen("scene.ppm","wb");fprintf(f,"P6 %d %d 255\n",W,H);for(int i=0;i<W*H;i++){u8 b[3]={out[i]>>16,out[i]>>8,out[i]};fwrite(b,1,3,f);}fclose(f);}
    double T[NM+3][64];static double TT[NM][5][64];for(int k=0;k<REP;k++){double st=0;for(int m=0;m<NM;m++){double s=0;for(int f=0;f<FR;f++){double a=now();step();double b=now();draw(m,0,H);s+=now()-b;st+=b-a;}T[m][k]=s/FR;}
      T[NM+1][k]=st/FR/NM;draw(C32,0,H);double s=0;for(int f=0;f<FR;f++){step();double b=now();dirty();s+=now()-b;}T[NM][k]=s/FR;s=now();for(int f=0;f<FR;f++)expand(PAD,PAD+H);T[NM+2][k]=(now()-s)/FR;}
    static const int MT[]={R32,V8,C32};for(NT=2;NT<=4;NT+=2){pthread_t th[4];pthread_barrier_init(&b0,0,NT);pthread_barrier_init(&b1,0,NT);for(long t=1;t<NT;t++)pthread_create(&th[t],0,wk,(void*)t);
      for(int k=0;k<REP;k++)for(int q=0;q<3;q++){double s=0;for(int f=0;f<FR;f++){step();double b=now();job=MT[q];pthread_barrier_wait(&b0);draw(job,0,H/NT);pthread_barrier_wait(&b1);s+=now()-b;}TT[MT[q]][NT][k]=s/FR;}
      job=-1;pthread_barrier_wait(&b0);for(int t=1;t<NT;t++)pthread_join(th[t],0);}
    printf("%dx%d guests=%d ground=%d scenery=%d dirtyfrac=%.2f\n",W,H,NG,NGr,NSc,dfrac);
#define P(n,a) {qsort(a,REP,8,cmp);printf("   %-40s med %6.2f  min %6.2f\n",n,a[REP/2],a[0]);}
    for(int m=0;m<NM;m++)P(NAME[m],T[m]);P("dirty 32px cells, 32-bit RLE",T[NM]);P("move+depth sort only",T[NM+1]);P("palette expansion only",T[NM+2]);
    for(NT=2;NT<=4;NT+=2)for(int q=0;q<3;q++){char n[80];sprintf(n,"%d threads: %s",NT,NAME[MT[q]]);P(n,TT[MT[q]][NT]);}fflush(stdout);}
}
