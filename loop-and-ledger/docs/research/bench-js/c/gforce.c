// 1) circular loop, r=10: rider g = (a - g)/9.81 on (forward, lateral, up) axes from finite-differenced 3-D motion vs v^2*kappa formula. 2) banked level turn.
#include <stdio.h>
#include <math.h>
#define G 9.81
int main(void){double r=10,v0=sqrt(5*G*r);double names[3]={0,M_PI/2,M_PI};for(int k=0;k<3;k++){double th=names[k],h=1e-4;double v2=v0*v0-2*G*r*(1-cos(th));
 // simulate short motion: theta''=-(g/r) sin th ; finite difference position
 double w=sqrt(v2)/r,al=-G/r*sin(th);double X[3],Y[3];for(int i=-1;i<=1;i++){double t=th+w*i*h+.5*al*h*h*i*i;X[i+1]=r*sin(t);Y[i+1]=r-r*cos(t);}double ax=(X[2]-2*X[1]+X[0])/h/h,ay=(Y[2]-2*Y[1]+Y[0])/h/h;double tx=cos(th),ty=sin(th),nx=-sin(th),ny=cos(th);
 double fn=(ax*nx+(ay+G)*ny)/G,ft=(ax*tx+(ay+G)*ty)/G;printf("loop theta=%3.0f deg v=%.2f: finite-diff Gz=%.3f Gx=%.3f | formula v^2/(r g)+cos=%.3f\n",th*180/M_PI,sqrt(v2),fn,ft,v2/(r*G)+cos(th));}
 double v=18,R=25,b=atan(v*v/(R*G));printf("level turn v=18 R=25: ideal bank %.1f deg, then Gz=%.3f Gy=%.3f; unbanked Gz=1 Gy=%.3f\n",b*180/M_PI,cos(b)+v*v/(R*G)*sin(b),v*v/(R*G)*cos(b)-sin(b),v*v/(R*G));
 // coast-down: 800 m level equivalents with rolling mu and quadratic drag
 double mu[]={.010,.017},m=6000,CdA=4;for(int i=0;i<2;i++){double x=0,u=25,dt=1/60.;while(x<800&&u>0){double a=-mu[i]*G-.5*1.2*CdA/m*u*u;u+=a*dt;if(u<0)u=0;x+=u*dt;if(u==0)break;}printf("mu=%.3f, m=6000 kg, CdA=4 m2 (assumed): 25 m/s after 800 m level -> %.2f m/s; head lost %.1f m of %.1f\n",mu[i],u,(625-u*u)/2/G,625/2/G);}}
