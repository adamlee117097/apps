// Ride physics. SI units throughout: metres, kilograms, seconds, radians (one tile = 4 m).
// Every flat ride is integrated from forces and torques at 128 steps a second with
// semi-implicit Euler, which keeps swinging motion from gaining energy by itself.
// Machine masses, torques and friction values are design choices, not measured data.
#pragma once
#include "world.h"
#define G_SI 9.81f
#define PDT (1.0f/128)
static float phys_loss=1;   // tests set this to 0 to check energy conservation

static inline float move_to(float v,float to,float d){return v<to?MINI(v+d,to):MAXI(v-d,to);}
// Rider's felt load: v = along the seat's "up" in g, l = sideways in g. Smoothed over about 0.08 s.
static void felt(Flat*f,float v,float l){
  f->g+=(v-f->g)*.1f;f->lat+=(l-f->lat)*.1f;
  f->gmax=MAXI(f->gmax,f->g);f->gmin=MINI(f->gmin,f->g);f->latm=MAXI(f->latm,fabsf(f->lat));if(f->g<.05f)f->air+=PDT;
}
static void flat_init(int type,Flat*f,u32 seed){
  memset(f,0,sizeof*f);f->seed=seed|1;f->g=1;
  if(type==R_BUMP)for(int i=0;i<10;i++){Body*o=&f->o[i];o->x=o->px=-5.2f+2.6f*(i%5);o->z=o->pz=i<5?-2.4f:2.4f;o->a=o->pa=i<5?0:PI;}
  if(type==R_POTS)for(int i=0;i<6;i++)f->o[i].a=f->o[i].pa=(float)i;
}
// load[i]: rider mass on seat group i (wheel gondolas, pots, cars, slide order); mass: total.
static void flat_begin(int type,Flat*f,const float*seat,int nr){
  f->t=0;f->ph=0;f->n=nr;f->cyc=0;f->g=1;f->lat=0;f->gmax=1;f->gmin=1;f->latm=f->air=f->vmax=0;f->mass=0;memset(f->load,0,sizeof f->load);
  int per=type==R_POTS?3:type==R_HALO||type==R_BUMP?2:1;for(int i=0;i<nr;i++){f->mass+=seat[i];f->load[MINI(23,i/per)]+=seat[i];}
  // keep ever-turning rides near zero so years of running never wear out the float
  if(type==R_GALLOP||type==R_HALO||type==R_DANDY||type==R_POTS||type==R_MANOR){float w=2*PI*floorf(f->a/(2*PI));f->a-=w;f->pa-=w;}
  if(type==R_POTS)for(int i=0;i<6;i++){float w=2*PI*floorf(f->o[i].a/(2*PI));f->o[i].a-=w;f->o[i].pa-=w;}
  if(type==R_COMET||type==R_GALLEON)f->a=f->v=0;
  if(type==R_POTS)for(int i=0;i<6;i++){Body*o=&f->o[i];float u=(rng_next(&f->seed)&255)/255.f;o->vx=f->load[i]>0?(.25f+.40f*u)*(rng_next(&f->seed)&1?1:-1):0;}
  if(type==R_SLIDE)for(int i=0;i<24;i++)memset(&f->o[i],0,sizeof(Body));
}
// Bumper cars: rigid discs with driven, steered wheels, sideways grip, elastic-ish rubber edges.
#define CAR_R .9f
static void cars_step(Flat*f,bool power,float dt){
  const float ax=6.5f,az=4.5f;float hit=0;
  for(int i=0;i<10;i++){Body*o=&f->o[i];float fx=sinf(o->a),fz=cosf(o->a),vf=o->vx*fx+o->vz*fz,vs=o->vx*fz-o->vz*fx,steer=0;
    if(power&&f->load[i]>0){
      if(rng_next(&f->seed)%384==0)o->tgt=rng_next(&f->seed)%10;            // about every 3 s: chase someone else
      Body*q=&f->o[o->tgt==i?(i+1)%10:o->tgt];float want=atan2f(q->x-o->x,q->z-o->z),d=want-o->a;d-=2*PI*roundf(d/(2*PI));steer=clampf(d*2,-1,1)*1.7f;
      vf+=1.6f*(1-vf/2.6f)*dt;}
    else vf-=clampf(vf,-1,1)*1.2f*dt*phys_loss;
    vs*=1-MINI(1,5*dt*phys_loss);o->w+=(steer-o->w)*MINI(1,4*dt*phys_loss);
    o->vx=vf*fx+vs*fz;o->vz=vf*fz-vs*fx;o->x+=o->vx*dt;o->z+=o->vz*dt;o->a+=o->w*dt;
    if(fabsf(o->x)>ax){float s=o->x>0?1:-1;o->x=s*ax;if(o->vx*s>0){hit=MAXI(hit,fabsf(o->vx)*1.5f);o->vx*=-.5f;o->w+=s*o->vz*.3f;}}
    if(fabsf(o->z)>az){float s=o->z>0?1:-1;o->z=s*az;if(o->vz*s>0){hit=MAXI(hit,fabsf(o->vz)*1.5f);o->vz*=-.5f;o->w-=s*o->vx*.3f;}}
    f->vmax=MAXI(f->vmax,fabsf(vf));}
  for(int i=0;i<10;i++)for(int j=i+1;j<10;j++){Body*a=&f->o[i],*b=&f->o[j];float dx=b->x-a->x,dz=b->z-a->z,d2=dx*dx+dz*dz;if(d2>=4*CAR_R*CAR_R||d2<1e-6f)continue;
    float d=sqrtf(d2),nx=dx/d,nz=dz/d,ma=1/(220+f->load[i]),mb=1/(220+f->load[j]),pen=2*CAR_R-d,k=pen/(ma+mb);a->x-=nx*k*ma;a->z-=nz*k*ma;b->x+=nx*k*mb;b->z+=nz*k*mb;
    float rv=(b->vx-a->vx)*nx+(b->vz-a->vz)*nz;if(rv>=0)continue;float J=-1.6f*rv/(ma+mb);a->vx-=nx*J*ma;a->vz-=nz*J*ma;b->vx+=nx*J*mb;b->vz+=nz*J*mb;
    float tv=(b->vx-a->vx)*-nz+(b->vz-a->vz)*nx,Jt=clampf(-tv/(ma+mb)*.3f,-.25f*J,.25f*J);a->vx-=-nz*Jt*ma;a->vz-=nx*Jt*ma;b->vx+=-nz*Jt*mb;b->vz+=nx*Jt*mb;a->w+=Jt*ma*.8f;b->w+=Jt*mb*.8f;
    hit=MAXI(hit,J*MAXI(f->load[i]>0?ma:0,f->load[j]>0?mb:0));}
  f->hit=MAXI(f->hit*(1-8*dt),hit/.12f/G_SI);felt(f,1,f->hit);                // a rubber edge takes about 0.12 s to give
}
#define SLIDE_LEN 32.33f
static const float PLUM_TOP=21.4f,PLUM_BRK=9.6f,PLUM_F=112000,PLUM_VC=8;
// Magnetic (eddy-current) brake: weak when slow, strongest at vc, weaker again when very fast.
static inline float eddy(float v,float fmax,float vc){float x=fabsf(v)/vc;return x<1e-4f?0:-(v>0?1:-1)*2*fmax/(x+1/x);}
// One 1/128 s step. Returns true once the ride is at rest and riders can leave.
static bool flat_step1(int type,Flat*f){
  const float dt=PDT;float run=RT[type].run;f->t+=dt;bool stop=f->t>run;
  switch(type){
  case R_GALLOP:{float I=50000+f->mass*14,al=clampf(((stop?0:.62f)-f->v)*90000,-14000,14000)/I-.015f*f->v;f->v+=al*dt;f->a+=f->v*dt;
      float R=4.4f,w3=3*f->v;f->vmax=MAXI(f->vmax,f->v*R);felt(f,1-.36f*w3*w3*sinf(3*f->a)/G_SI,f->v*f->v*R/G_SI);if(stop&&f->v<.012f){f->v=0;return true;}break;}
  case R_HALO:{const float R=7.4f;float I=330000,T=0;for(int i=0;i<12;i++){I+=f->load[i]*R*R;T-=f->load[i]*G_SI*R*cosf(f->a+i*PI/6);}
      float tgt=stop?0:.30f,M=clampf((tgt-f->v)*700000,-60000,60000);           // drive tyres push against the lopsided load
      float al=(M+T)/I-.01f*f->v;f->v+=al*dt;if(stop&&fabsf(f->v)<.07f){f->v=move_to(f->v-al*dt,0,.05f*dt);al=0;}f->a+=f->v*dt;
      for(int i=0;i<12;i++){Body*o=&f->o[i];float q=f->a+i*PI/6,c=cosf(q),s=sinf(q),ax=R*(-al*s-f->v*f->v*c),ay=R*(al*c-f->v*f->v*s),l=1.2f;
        o->w+=(-((G_SI+ay)*sinf(o->a)+ax*cosf(o->a))/l-.35f*o->w)*dt;o->a+=o->w*dt;}
      f->vmax=MAXI(f->vmax,f->v*R);felt(f,1-R*f->v*f->v*sinf(f->a)/G_SI,sinf(f->o[0].a));if(stop&&f->v<=.0005f){f->v=0;return true;}break;}
  case R_PLUMMET:{float m=2500+f->mass,a=0;   // a: height, v: speed, ph: 0 hoist, 1 hold, 2 drop
      if(f->ph==0){float to=MINI(3.2f,(PLUM_TOP-f->a)*1.5f+.05f),v=f->v;f->v=move_to(f->v,to,1.6f*dt);a=(f->v-v)/dt;f->a+=f->v*dt;if(f->a>=PLUM_TOP-.02f){f->a=PLUM_TOP;f->v=0;f->ph=1;f->b=0;}}
      else if(f->ph==1){f->b+=dt;if(f->b>2.4f)f->ph=2;}
      else{a=-G_SI-.6f*4*f->v*fabsf(f->v)/m*phys_loss;if(f->a<PLUM_BRK)a+=eddy(f->v,PLUM_F,PLUM_VC)/m;if(f->a<.5f)a+=(-30*(f->a)-9*f->v)+G_SI*MINI(1,1-f->a);
        f->v+=a*dt;f->a+=f->v*dt;if(f->a<.03f&&fabsf(f->v)<.12f){f->a=0;f->v=0;f->cyc++;if(f->cyc>=2)return true;f->ph=0;}}
      f->vmax=MAXI(f->vmax,fabsf(f->v));felt(f,1+a/G_SI,0);break;}
  case R_DANDY:{const float L=5;float w0=f->v;f->v=move_to(f->v,stop?0:1.18f,.13f*dt);(void)w0;f->a+=f->v*dt;f->b=move_to(f->b,stop?0:1,.16f*dt);float big=0,tau=.10f*f->b,W2=f->v*f->v;
      for(int i=0;i<24;i++){Body*o=&f->o[i];float R=i&1?3.2f:4.2f,s=sinf(o->a),c=cosf(o->a),ph=f->a+i*PI/12;
        float al=(W2*(R+L*s)*c-G_SI*(s*cosf(tau)+c*sinf(tau)*cosf(ph)))/L-(.10f+(stop?.5f:0))*o->w*phys_loss;o->w+=al*dt;o->a+=o->w*dt;big=MAXI(big,fabsf(o->a)+fabsf(o->w));
        if(i==0){f->vmax=MAXI(f->vmax,f->v*(R+L*s));felt(f,(W2*(R+L*s)*s+G_SI*c+L*o->w*o->w)/G_SI,0);}}
      if(stop&&f->v==0&&big<.06f){for(int i=0;i<24;i++)f->o[i].w=0;return true;}break;}
  case R_GALLEON:{const float L=7.9f;float m=5000+f->mass,c=cosf(f->a)-L*f->v*f->v/(2*G_SI),amp=acosf(clampf(c,-1,1)),al=-G_SI/L*sinf(f->a)-(.012f*f->v+.012f*f->v*fabsf(f->v))*phys_loss;
      if(fabsf(f->a)<.35f){float F=20000/(m*L)*7.4f/7.4f;if(!stop&&amp<1.22f)al+=f->v>=0?F:-F;if(stop)al-=clampf(f->v*8,-1,1)*F*1.3f;}
      f->v+=al*dt;f->a+=f->v*dt;float r=8.7f,d=.64f;f->vmax=MAXI(f->vmax,fabsf(f->v)*r);
      felt(f,(f->v*f->v*r*cosf(d)+al*r*sinf(d))/G_SI+cosf(f->a),(-f->v*f->v*r*sinf(d)+al*r*cosf(d))/G_SI+sinf(f->a));if(stop&&amp<.03f){f->a=f->v=0;return true;}break;}
  case R_POTS:{f->v=move_to(f->v,stop?0:.95f,.17f*dt);f->a+=f->v*dt;float q=0;for(int i=0;i<6;i++){Body*o=&f->o[i];o->w+=((stop?0:o->vx)-(.25f+(stop?.6f:0))*o->w)*dt;o->a+=o->w*dt;q=MAXI(q,fabsf(o->w));}
      Body*o=&f->o[0];float w=f->v+o->w,cx=f->v*f->v*3.52f,cp=w*w*.65f,an=o->a;f->vmax=MAXI(f->vmax,f->v*3.52f+fabsf(w)*.65f);felt(f,1,hypotf(cx+cp*cosf(an),cp*sinf(an))/G_SI);
      if(stop&&f->v==0&&q<.05f){for(int i=0;i<6;i++)f->o[i].w=0;return true;}break;}
  case R_COMET:{const float L=7.8f,C=5.6f,mc=3400;float m=2500+f->mass,I=m*L*L+mc*C*C,M=m*L-mc*C,N;   // counterweighted arm on a geared motor
      if(!stop)N=fabsf(f->v)<1.42f?(f->v>=0?53000:-53000):0;else N=-clampf(I*(.7f*f->v+(fabsf(f->v)<.5f?.25f*sinf(f->a):0)),-150000,150000);   // slows the arm, then drives it home: a light load barely swings back by itself
      float al=(-M*G_SI*sinf(f->a)+N)/I-.01f*f->v;f->v+=al*dt;f->a+=f->v*dt;f->vmax=MAXI(f->vmax,fabsf(f->v)*L);
      felt(f,(f->v*f->v*L)/G_SI+cosf(f->a),(al*L)/G_SI+sinf(f->a));if(stop&&fabsf(sinf(f->a))<.02f&&cosf(f->a)>0&&fabsf(f->v)<.02f){f->a=f->pa=0;f->v=0;return true;}break;}
  case R_BUMP:{cars_step(f,!stop,dt);if(stop){float q=0;for(int i=0;i<10;i++)q=MAXI(q,fabsf(f->o[i].vx)+fabsf(f->o[i].vz));if(q<.06f){for(int i=0;i<10;i++)f->o[i].vx=f->o[i].vz=f->o[i].w=0;return true;}}break;}
  case R_SLIDE:{bool all=true;const float sa=.272f,ca=.962f,mu=.16f,r=2.2f;for(int i=0;i<f->n;i++){Body*o=&f->o[i];if(f->t<i*1.3f){all=false;continue;}if(o->x>=SLIDE_LEN)continue;all=false;
        float hv=o->vx*ca,N=hypotf(ca*G_SI,hv*hv/r);o->vx=MAXI(o->vx+(G_SI*sa-mu*N*phys_loss)*dt,.3f);o->x+=o->vx*dt;f->vmax=MAXI(f->vmax,o->vx);if(i==0)felt(f,ca,hv*hv/r/G_SI);}
      return all;}
  default:felt(f,1,.05f);f->a+=dt;return stop;
  }
  if(f->t>run+90){float s=f->a;(void)s;if(type!=R_GALLOP&&type!=R_HALO&&type!=R_POTS&&type!=R_DANDY)f->a=0;f->v=0;return true;} // safety net; tests check it is never used
  return false;
}
static void flat_prev(Flat*f){f->pa=f->a;f->pb=f->b;for(int i=0;i<24;i++){Body*o=&f->o[i];o->px=o->x;o->pz=o->z;o->pa=o->a;}}

// Ratings come from a full-load test cycle, plus a fixed "appeal" for view, theme and looks.
typedef struct {float vmax,gmax,gmin,lat,air,time,thrill,force,queasy;} FlatRate;
static FlatRate FR[R_N];
static void flat_rate_all(void){
  static const float APPEAL[10]={2.35f,3.1f,1.9f,2.8f,2.3f,1.6f,4.2f,2.5f,1.7f,1.7f},SPIN[10]={.35f,.1f,.2f,2.1f,2.5f,2.6f,.1f,3.0f,.1f,.35f};
  for(int t=0;t<10;t++){Flat f;flat_init(t,&f,7);float seat[64];for(int i=0;i<RT[t].cap;i++)seat[i]=70;flat_begin(t,&f,seat,RT[t].cap);int n=0;while(!flat_step1(t,&f)&&n<128*300)n++;
    FlatRate*r=&FR[t];r->vmax=f.vmax;r->gmax=f.gmax;r->gmin=f.gmin;r->lat=f.latm;r->air=f.air;r->time=n*PDT;
    r->thrill=APPEAL[t]+f.vmax*.12f+(f.gmax-1)*.75f+MAXI(0,1-f.gmin)*.75f+MINI(f.latm,1.5f)*.35f+f.air*.2f;
    r->force=.5f+f.vmax*.12f+(f.gmax-1)*1.25f+MAXI(0,1-f.gmin)*1.2f+MINI(f.latm,2)*.75f+f.air*.15f;
    r->queasy=.6f+SPIN[t]+MINI(f.latm,1.5f)*.8f+MAXI(0,1-f.gmin)*.8f+f.vmax*.04f;}
}
