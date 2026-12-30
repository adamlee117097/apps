// frictionless closed circuit, 1-D along arc length, 1 simulated hour; error as head in metres dE/(m g)
#include <stdio.h>
#include <math.h>
#define G 9.81
#define L 800.0
#define P (2*M_PI/L)
static double h(double s){return 15+9*cos(P*s)+4*cos(3*P*s)+2*cos(7*P*s);}static double A(double s){return G*P*(9*sin(P*s)+12*sin(3*P*s)+14*sin(7*P*s));}
static float Tn[1601];static double At(double s){s=fmod(s,L);if(s<0)s+=L;double f=s*2;int i=(int)f;if(i>1599)i=1599;return Tn[i]+(Tn[i+1]-Tn[i])*(f-i);}
int main(void){for(int i=0;i<=1600;i++)Tn[i]=A(i*.5);const char*nm[]={"explicit Euler","semi-implicit Euler","velocity Verlet","RK4","semi-impl, float32 0.5m table"};double dts[]={1/240.,1/120.,1/60.,1/40.,1/30.,1/15.,8/60.};
 for(int d=0;d<7;d++)for(int k=0;k<5;k++){double s=0,v=3,dt=dts[d],E0=h(0)+4.5/G,mx=0,fs=0,ls=0,e=0;long n=lround(3600/dt),fc=0,lc=0;for(long i=0;i<n;i++){if(k==0){double a=A(s);s+=v*dt;v+=a*dt;}else if(k==1){v+=A(s)*dt;s+=v*dt;}else if(k==2){v+=A(s)*dt/2;s+=v*dt;v+=A(s)*dt/2;}else if(k==3){double a=A(s),b=A(s+v*dt/2),c=A(s+v*dt/2+a*dt*dt/4),q=A(s+v*dt+b*dt*dt/2);s+=v*dt+dt*dt/6*(a+b+c);v+=dt/6*(a+2*b+2*c+q);}else{v+=At(s)*dt;s+=v*dt;}e=h(s)+v*v/(2*G)-E0;if(fabs(e)>mx)mx=fabs(e);if(i<n/20){fs+=e;fc++;}if(i>=n-n/20){ls+=e;lc++;}}
  printf("dt=1/%-6.1f %-30s maxErr=%.5f m  meanDrift/h=%+.5f m  laps=%.2f\n",1/dt,nm[k],mx,ls/lc-fs/fc,s/L);}
 // friction stall test: hill with v small; sign-flip friction chatter
 for(int k=0;k<2;k++){double v=0.02,dt=1/60.,mu=0.015*G;int flips=0;for(int i=0;i<600;i++){double o=v;if(k==0)v-=copysign(mu,v)*dt;else v=fabs(v)<=mu*dt?0:v-copysign(mu,v)*dt;if(o*v<0)flips++;}printf("flat-track friction stop %s: velocity sign flips in 10 s=%d final v=%.4f\n",k?"clamped":"naive",flips,v);}}
