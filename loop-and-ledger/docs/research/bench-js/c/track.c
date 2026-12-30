// 20 trains x 6 cars: uniform arc-length table lerp vs binary search + spline eval
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e6+t.tv_nsec*1e-3;}static int cmp(const void*a,const void*b){double x=*(double*)a,y=*(double*)b;return x<y?-1:x>y;}
#define C 60
#define M (C*200)
static float cp[C][3];static double cu[M+1];static float*T;static double L,ds;static int n;
static void cr(double u,double*o){int i=(int)u;double t=u-i,t2=t*t,t3=t2*t;float*a=cp[(i-1+C)%C],*b=cp[i%C],*c=cp[(i+1)%C],*d=cp[(i+2)%C];for(int k=0;k<3;k++)o[k]=.5*(2*b[k]+(c[k]-a[k])*t+(2*a[k]-5*b[k]+4*c[k]-d[k])*t2+(3*b[k]-a[k]-3*c[k]+d[k])*t3);}
static void build(double st){double p[3],q[3];cr(0,p);L=0;for(int i=1;i<=M;i++){cr((double)i/M*C,q);double x=q[0]-p[0],y=q[1]-p[1],z=q[2]-p[2];L+=sqrt(x*x+y*y+z*z);cu[i]=L;memcpy(p,q,sizeof p);}n=(int)round(L/st);ds=L/n;free(T);T=malloc((n+1)*32);int j=0;for(int i=0;i<=n;i++){double s=i*ds;while(j<M-1&&cu[j+1]<s)j++;double f=(s-cu[j])/(cu[j+1]-cu[j]);cr(fmod((j+f)/M*C,C),q);for(int k=0;k<3;k++)T[i*8+k]=q[k];}
 for(int i=0;i<=n;i++){float*a=T+((i-1+n)%n)*8,*b=T+((i+1)%n)*8,*o=T+i*8,x=b[0]-a[0],y=b[1]-a[1],z=b[2]-a[2],l=sqrtf(x*x+y*y+z*z);o[3]=x/l;o[4]=y/l;o[5]=z/l;o[6]=0;o[7]=1;}}
static double s0[20],vv[20];static float out[120][8];
static void adv(int t,double acc){vv[t]+=-9.81*acc/6/60;s0[t]+=vv[t]/60;if(s0[t]>=L)s0[t]-=L;else if(s0[t]<0)s0[t]+=L;}
static void lut(void){double inv=1/ds;for(int t=0;t<20;t++){double acc=0;for(int c=0;c<6;c++){double s=s0[t]-c*2.5;if(s<0)s+=L;double f=s*inv;int i=(int)f;if(i>=n)i=n-1;float w=f-i,*a=T+i*8,*o=out[t*6+c];for(int k=0;k<8;k++)o[k]=a[k]+(a[k+8]-a[k])*w;acc+=o[4];}adv(t,acc);}}
static void bin(void){for(int t=0;t<20;t++){double acc=0;for(int c=0;c<6;c++){double s=s0[t]-c*2.5;if(s<0)s+=L;int lo=0,hi=M;while(hi-lo>1){int m=(lo+hi)/2;if(cu[m]<=s)lo=m;else hi=m;}double u=(lo+(s-cu[lo])/(cu[hi]-cu[lo]))/M*C,q[3],r[3];cr(fmod(u,C),q);cr(fmod(u+.001,C),r);double x=r[0]-q[0],y=r[1]-q[1],z=r[2]-q[2],l=sqrt(x*x+y*y+z*z);float*o=out[t*6+c];o[0]=q[0];o[1]=q[1];o[2]=q[2];o[4]=y/l;acc+=y/l;}adv(t,acc);}}
int main(int c,char**v){for(int i=0;i<C;i++){double a=(double)i/C*2*M_PI;cp[i][0]=120*cos(a)+20*cos(3*a);cp[i][1]=15+12*sin(2*a)+6*sin(5*a);cp[i][2]=80*sin(a)+15*sin(4*a);}double b[51];for(int i=0;i<51;i++){double t=now();build(.25);b[i]=now()-t;}qsort(b,51,8,cmp);for(int i=0;i<20;i++){s0[i]=i*L/20;vv[i]=15;}void(*f)(void)=v[1][0]=='l'?lut:bin;static double d[1001];for(int i=0;i<1001;i++){double t=now();for(int k=0;k<200;k++)f();d[i]=(now()-t)/200;}qsort(d,1001,8,cmp);printf("%.4f %.1f %d %.1f %.0f\n",d[500],d[500]*1000/120,n,L,b[25]);if(out[0][0]>1e9)puts("");}
