// Coaster track: piece geometry, collision, physics, scoring and auto-finish.
#include "world.h"
#define GRAV 2.4525f            // 9.81 m/s^2 with one tile = 4 m
#define MPT 4.0f                // metres per tile
Track TK[MAXCOAST];
static const float RAD[4]={1.5f,2.5f,3.5f,5.5f};
static const int TURN_DY[4]={5,8,11,17};
static float slope_m(int s){return s==0?0:s==1?.5f:s==2?1.5f:s==-1?-.5f:-1.5f;}

// Loop profile: radius shrinks from bottom to top, so rider forces stay even.
#define LN 96
static float lpx[LN+1],lpy[LN+1],lplen;
static void loop_init(void){
  float rt=1.15f,rb=rt+3/(PI/2),x=0,y=0,L=0;int sub=16;
  lpx[0]=lpy[0]=0;
  for(int i=0;i<LN;i++){
    for(int k=0;k<sub;k++){float th=(i+(k+.5f)/sub)/LN*2*PI,d=2*PI/LN/sub,r=rt+(rb-rt)*(1+cosf(th))/2;x+=cosf(th)*r*d;y+=sinf(th)*r*d;L+=r*d;}
    lpx[i+1]=x;lpy[i+1]=y;
  }
  lplen=L;
}

static int piece_tiles(const Piece*p){return p->type==P_STRAIGHT?(p->s0==p->s1?1:3):p->type==P_LOOP?3:p->type==P_CORK?10:1;}
static int piece_dy(const Piece*p){
  if(p->type==P_STRAIGHT){float m=(slope_m(p->s0)+slope_m(p->s1))*.5f*piece_tiles(p)*4;return (int)lrintf(m);}
  if(p->type==P_TURN)return p->s0*TURN_DY[p->rad];
  return 0;
}
static float piece_len(const Piece*p){
  if(p->type==P_TURN){float h=RAD[p->rad]*PI/2,d=piece_dy(p)*.25f;return sqrtf(h*h+d*d);}
  if(p->type==P_LOOP)return lplen;
  if(p->type==P_CORK)return 11.1f;
  float n=piece_tiles(p),d=piece_dy(p)*.25f;return sqrtf(n*n+d*d);
}
static void piece_end(const Piece*p,s16*hx,s16*hz,s16*hy,u8*dir,s8*slope){
  int f,r,d=p->dir;
  if(p->type==P_TURN){f=r=(int)(RAD[p->rad]*2);r*=p->side;d=(d+(p->side>0?1:3))&3;}
  else {f=piece_tiles(p)*2;r=(p->type==P_LOOP||p->type==P_CORK)?p->side*2:0;}
  int o=p->dir,rt=(o+1)&3; // right of forward dir o is dir o+1
  *hx=p->hx+DX[o]*f+DX[rt]*r;*hz=p->hz+DZ[o]*f+DZ[rt]*r;*hy=p->hy+piece_dy(p);*dir=d;*slope=p->s1;
}
// Local evaluation: x right, y up, z forward. up is the unbanked up vector.
static void piece_eval(const Piece*p,float t,V3*pos,V3*up){
  *up=v3(0,1,0);
  switch(p->type){
  case P_TURN:{float r=RAD[p->rad],th=t*PI/2,d=piece_dy(p)*.25f,m=slope_m(p->s0)*r*PI/2;
    float t2=t*t,t3=t2*t;float y=(t3-2*t2+t)*m+(3*t2-2*t3)*d+(t3-t2)*m;
    *pos=v3(p->side*(r-r*cosf(th)),y,r*sinf(th));break;}
  case P_LOOP:{float f=t*LN;int i=clampi((int)f,0,LN-1);f-=i;float th=t*2*PI;
    *pos=v3(p->side*(t-sinf(2*PI*t)/(2*PI)),lerpf(lpy[i],lpy[i+1],f),lerpf(lpx[i],lpx[i+1],f));*up=v3(0,cosf(th),-sinf(th));break;}
  case P_CORK:{ // a helix round a level axis: "up" always points at the axis, so riders are pressed into the seat
    const float R=.68f,w=.42f;float q=t<w?t*t/(2*w):t>1-w?1-w-(1-t)*(1-t)/(2*w):t-w/2,a=2*PI*q/(1-w);
    *pos=v3(p->side*(R*sinf(a)+smooth01(t)),R*(1-cosf(a)),10*t);*up=v3(-p->side*sinf(a),cosf(a),0);break;}
  default:{float n=piece_tiles(p),u=t*n,a=slope_m(p->s0),b=slope_m(p->s1);
    *pos=v3(0,a*u+(b-a)*u*u/(2*n),u);}
  }
}
static V3 piece_world(const Piece*p,V3 l){
  int o=p->dir,r=(o+1)&3;
  return v3(p->hx*.5f+DX[o]*l.z+DX[r]*l.x,p->hy*.25f+l.y,p->hz*.5f+DZ[o]*l.z+DZ[r]*l.x);
}
static V3 piece_worlddir(const Piece*p,V3 l){int o=p->dir,r=(o+1)&3;return v3(DX[o]*l.z+DX[r]*l.x,l.y,DZ[o]*l.z+DZ[r]*l.x);}

// ---- occupancy ----------------------------------------------------------
typedef struct {s16 x,z;float y0,y1;} Cell;
static int piece_cells(const Piece*p,Cell*c,int max){
  int n=0,m=p->type==P_LOOP?80:p->type==P_TURN||p->type==P_CORK?44:24;
  for(int i=0;i<=m;i++){
    V3 l,u;piece_eval(p,.01f+.98f*i/m,&l,&u);V3 w=piece_world(p,l);
    int x=(int)floorf(w.x),z=(int)floorf(w.z),k;
    // a loop passes over itself, so keep its rising and falling halves apart
    for(k=n-1;k>=0;k--)if(c[k].x==x&&c[k].z==z&&w.y>c[k].y0-.6f&&w.y<c[k].y1+.6f)break;
    if(k<0){if(n==max)break;k=n++;c[k].x=x;c[k].z=z;c[k].y0=c[k].y1=w.y;}
    if(w.y<c[k].y0)c[k].y0=w.y;
    if(w.y>c[k].y1)c[k].y1=w.y;
  }
  return n;
}
typedef struct {int next;s16 co,pi;float y0,y1;} Occ;
static int occ_head[MAPN*MAPN];static Occ*occ;static int nocc,cocc;
static void occ_add(int co,int pi,const Piece*p){
  Cell c[64];int n=piece_cells(p,c,64);
  for(int i=0;i<n;i++)if(INMAP(c[i].x,c[i].z)){
    if(nocc==cocc){cocc=cocc?cocc*2:4096;occ=realloc(occ,sizeof(Occ)*cocc);}
    int t=TIDX(c[i].x,c[i].z);occ[nocc]=(Occ){occ_head[t],co,pi,c[i].y0,c[i].y1};occ_head[t]=nocc++;
  }
}
static void occ_rebuild(void){
  nocc=0;memset(occ_head,-1,sizeof occ_head);
  for(int c=0;c<MAXCOAST;c++)if(W->co[c].used)for(int i=0;i<W->co[c].np;i++)occ_add(c,i,&W->co[c].p[i]);
}
static float track_low_over(int x,int z){float m=1e9f;for(int k=occ_head[TIDX(x,z)];k>=0;k=occ[k].next)if(occ[k].y0<m)m=occ[k].y0;return m;}
static const char*piece_blocked(const Piece*p,int co){
  Cell c[64];int n=piece_cells(p,c,64);
  for(int i=0;i<n;i++){
    int x=c[i].x,z=c[i].z;
    if(x<1||z<1||x>=MAPN-1||z>=MAPN-1)return "That runs off the edge of the park";
    const Tile*t=&W->t[TIDX(x,z)];float top=tile_top(x,z);
    if(c[i].y0<top+.2f)return "The ground is in the way";
    if(tile_wet(x,z)&&c[i].y0<W->water*STEP+.2f)return "Too close to the water";
    if(t->kind&&c[i].y0<top+.74f)return "Too low over a path";
    if(t->part==PART_GATE&&t->ride==255)return "The park gate is in the way";
    if(t->ride&&t->ride!=255){
      const Ride*r=&W->ride[t->ride-1];float h=t->part==PART_BODY?RT[r->type].h:1.1f;
      bool own=r->coaster==co+1&&t->part==PART_BODY;
      if(!own&&c[i].y0<r->h*STEP+h+.2f)return "A ride is in the way";
    }
    for(int k=occ_head[TIDX(x,z)];k>=0;k=occ[k].next)if(c[i].y0<occ[k].y1+.72f&&c[i].y1>occ[k].y0-.72f)return "Too close to other track";
    if(c[i].y1>16)return "That is as high as the engineers will go";
  }
  return 0;
}

// ---- sampled track ------------------------------------------------------
static void trk_push(Track*k,TS_ s){if(k->n==k->cap){k->cap=k->cap?k->cap*2:1024;k->s=realloc(k->s,sizeof(TS_)*k->cap);}k->s[k->n++]=s;}
static void track_build(Track*k,const Piece*ps,int np,bool closed){
  static V3*dp,*du;static float*dl;static u16*di;static int cap;int n=0,pend[MAXPIECE+1];
  k->n=0;k->len=0;k->station=0;k->nhold=0;k->closed=closed;
  if(!np)return;
  for(int i=0;i<np;i++){
    int m=(int)(piece_len(&ps[i])/.04f)+2;
    if(n+m+1>cap){cap=(n+m+1)*2;dp=realloc(dp,sizeof(V3)*cap);du=realloc(du,sizeof(V3)*cap);dl=realloc(dl,4*cap);di=realloc(di,2*cap);}
    for(int j=i?1:0;j<=m;j++){V3 l,u;piece_eval(&ps[i],j/(float)m,&l,&u);dp[n]=piece_world(&ps[i],l);du[n]=piece_worlddir(&ps[i],u);di[n]=i;
      dl[n]=n?dl[n-1]+vlen(vsub(dp[n],dp[n-1])):0;n++;}
    pend[i]=n-1;
  }
  // Ease every change of direction: averaging the centre line over +-0.6 tile, twice, makes curvature
  // ramp in and out instead of switching on at piece joints, which is what real transition curves do.
  {static V3*tmp;static int tcap;if(n>tcap){tcap=n*2;tmp=realloc(tmp,sizeof(V3)*tcap);}const int w=15;int M=closed?n-1:n;
   if(M>4*w)for(int pass=0;pass<4;pass++){V3*a=pass&1?du:dp;V3 sum={0};
     #define AT(i) (closed?a[((i)%M+M)%M]:(i)<0?vsub(vmul(a[0],pass&1?0:2),vmul(a[MINI(-(i),M-1)],pass&1?-1:1)):(i)>=M?vsub(vmul(a[M-1],pass&1?0:2),vmul(a[MAXI(0,2*(M-1)-(i))],pass&1?-1:1)):a[i])
     for(int i=-w;i<=w;i++)sum=vadd(sum,AT(i));
     for(int i=0;i<M;i++){tmp[i]=vmul(sum,1.0f/(2*w+1));sum=vadd(sum,vsub(AT(i+w+1),AT(i-w)));}
     #undef AT
     memcpy(a,tmp,sizeof(V3)*M);if(closed)a[n-1]=a[0];}}
  dl[0]=0;for(int i=1;i<n;i++)dl[i]=dl[i-1]+vlen(vsub(dp[i],dp[i-1]));
  for(int i=0;i<np;i++){
    float e=dl[pend[i]];if(ps[i].type==P_STATION)k->station=e;
    bool lift_end=(ps[i].flags&PF_CHAIN)&&ps[i].s0>0&&!(i+1<np&&(ps[i+1].flags&PF_CHAIN));
    if((ps[i].type==P_STATION&&(i+1==np||ps[i+1].type!=P_STATION))||lift_end||ps[i].type==P_BLOCK)if(k->nhold<40)k->hold[k->nhold++]=e-.15f;
  }
  k->len=dl[n-1];int cnt=(int)(k->len/DS);if(cnt<2)cnt=2;float step=k->len/cnt;int j=0;
  static float*roll,*r2;static int rc;
  for(int i=0;i<=cnt;i++){
    float s=MINI(i*step,k->len);while(j<n-2&&dl[j+1]<s)j++;
    float f=clampf((s-dl[j])/MAXI(dl[j+1]-dl[j],1e-6f),0,1);TS_ q={0};
    q.p=vlerp(dp[j],dp[j+1],f);q.u=vnorm(vlerp(du[j],du[j+1],f));q.t=vnorm(vsub(dp[j+1],dp[j]));
    q.piece=di[j+1];const Piece*p=&ps[q.piece];q.fl=p->flags;q.ty=p->type;trk_push(k,q);
  }
  int N=k->n;if(N>rc){rc=N*2;roll=realloc(roll,4*rc);r2=realloc(r2,4*rc);}
  #define IX(i) (closed?(((i)%(N-1)+(N-1))%(N-1)):clampi(i,0,N-1))
  static float*vv;static int vc_;if(N>vc_){vc_=N*2;vv=realloc(vv,4*vc_);}{float q=.81f; // energy balance from the station on: speed squared at each sample
    for(int i=0;i<N;i++){const TS_*a=&k->s[i];if(i)q-=2*GRAV*(a->p.y-a[-1].p.y)+step*(.036f*GRAV+.007f*q);if(q<.72f)q=.72f;if(a->ty==P_BOOST)q=MINI(q+6*step,30);if(a->ty==P_BRAKE)q=MAXI(MINI(q,4.84f),q-4.8f*step);if(a->ty==P_BLOCK)q=MAXI(1,q-6*step);if(a->ty==P_STATION)q=.81f;vv[i]=q;}}
  for(int i=0;i<N;i++){const Piece*p=&ps[k->s[i].piece];
    // Bank each turn for the speed the train will have there, so riders are pushed into the seat, not sideways.
    roll[i]=0;if(p->type==P_TURN&&(p->flags&PF_BANK)){float b=atanf(vv[i]/(RAD[p->rad]*GRAV));roll[i]=p->side*clampf(b,.12f,1.25f);}}
  for(int pass=0;pass<2;pass++){int w=6;for(int i=0;i<N;i++){float s=0;for(int d=-w;d<=w;d++)s+=roll[IX(i+d)];r2[i]=s/(2*w+1);}memcpy(roll,r2,4*N);}
  static V3*tt;static int tc;if(N>tc){tc=N*2;tt=realloc(tt,sizeof(V3)*tc);}
  for(int i=0;i<N;i++)tt[i]=vnorm(vsub(k->s[IX(i+1)].p,k->s[IX(i-1)].p));
  if(!closed){tt[0]=k->s[0].t;tt[N-1]=k->s[N-1].t;}
  for(int i=0;i<N;i++){
    TS_*q=&k->s[i];q->t=tt[i];q->dy=q->t.y;
    int w=3;int a=IX(i-w),b=IX(i+w);q->k=vmul(vsub(tt[b],tt[a]),1/(2*w*step));
    V3 u=vnorm(vmad(q->u,q->t,-vdot(q->u,q->t)));
    if(roll[i]!=0){V3 r=vcross(u,q->t);u=vadd(vmul(u,cosf(roll[i])),vmul(r,sinf(roll[i])));}
    q->u=u;
  }
  #undef IX
}
static void track_at(const Track*k,float s,V3*p,V3*t,V3*u){
  if(k->closed){s=fmodf(s,k->len);if(s<0)s+=k->len;}else s=clampf(s,0,k->len);
  float f=s/k->len*(k->n-1);int i=clampi((int)f,0,k->n-2);f-=i;const TS_*a=&k->s[i],*b=a+1;
  *p=vlerp(a->p,b->p,f);*t=vnorm(vlerp(a->t,b->t,f));*u=vnorm(vlerp(a->u,b->u,f));
}
static inline const TS_*track_smp(const Track*k,float s){
  if(k->closed){if(s<0)s+=k->len;else if(s>=k->len)s-=k->len;}
  return &k->s[clampi((int)(s/k->len*(k->n-1)+.5f),0,k->n-1)];
}

// ---- motion -------------------------------------------------------------
#define CARLEN 0.62f
// Per style: car mass and drag area, rolling loss as a share of the load on the wheels. Chosen for play.
static const struct{float car,cda,rr;}TRAIN[3]={{800,5.0f,.011f},{1000,6.0f,.016f},{450,2.6f,.012f}};
// One step of a train as a chain of cars on the rail, each feeling the slope and curve under it.
// riders: total rider mass in kg. A loaded train carries more momentum past the same air drag.
// stop: distance to a point where the train has to halt, or below 0 when the way is clear. Only a station, a
// block brake or a lift can hold a train, and they brake as hard as that distance needs.
#define STOP_G 1.5f
static float train_step(const Track*k,int style,int cars,float riders,float*s,float*v,float dt,float stop){
  float g=0,load=0,lift=0,boost=0,brake=0,block=0,stat=0,V=*v;
  for(int c=0;c<cars;c++){
    float q=*s-c*CARLEN;if(q<0&&!k->closed)q=0;const TS_*t=track_smp(k,q);g+=t->dy;
    V3 n=vmul(t->k,V*V);n.y+=GRAV;n=vmad(n,t->t,-vdot(n,t->t));load+=vlen(n);      // force pressing the wheels on the rail
    if(t->fl&PF_CHAIN)lift=1;
    if(t->ty==P_BOOST)boost=1;else if(t->ty==P_BRAKE)brake=1;else if(t->ty==P_BLOCK)block=1;else if(t->ty==P_STATION)stat=1;
  }
  float m=TRAIN[style].car*cars+riders,a=-GRAV*g/cars,drag=.6f*TRAIN[style].cda*MPT/m;  // half air density x area / mass, in tiles
  a-=((V>0?1:V<0?-1:0)*TRAIN[style].rr*load/cars+drag*V*fabsf(V))*phys_loss;
  V+=a*dt;
  float need=stop>=0?V*V/(2*MAXI(stop,.002f)):0;bool halt=stop>=0&&(block||stat||lift);
  if(halt){ // brake at the usual rate or harder if the distance demands it, roll up slowly, stop on the mark
    float c=stat?.9f:1,usual=V>c?MAXI(V-(stat?3.5f:3.0f)*dt,c):need<.3f?MINI(c,V+dt):V;V=MAXI(MINI(V-need*dt,usual),.08f);
    if(need<.3f&&usual>V)V=usual;}
  // Drive wheels and chains pull away at a steady rate and never let a train slow below that ramp.
  #define PUSH(t) MAXI(V,MINI(*v+1.5f*dt,t))
  else if(lift)V=PUSH(.85f);
  if(boost&&!halt){if(V<5.5f)V=MINI(V+(3.0f-a)*dt,5.5f);}
  if(brake&&!stat&&!block&&V>2.2f)   // the strongest brake in reach acts; they are controlled together, so they don't add up
   V=MAXI(V-2.4f*dt,2.2f);
  if(block&&!halt){if(V>1.0f){if(!boost)V=MAXI(V-3.0f*dt,1.0f);}else V=PUSH(1.0f);}   // a launch under any car wins over these brakes
  if(stat&&!halt){if(V>.9f){if(!boost)V=MAXI(V-3.5f*dt,.9f);}else V=PUSH(.9f);}
  #undef PUSH
  *v=V;*s+=V*dt;return V*dt;
}
static void gforce(const Track*k,float s,float v,float*vert,float*lat){
  const TS_*q=track_smp(k,s);V3 f=vmul(q->k,v*v);f.y+=GRAV;
  *vert=vdot(f,q->u)/GRAV;*lat=vdot(f,vcross(q->u,q->t))/GRAV;
}
static int train_cars(int style){return style==2?3:style==1?5:5;}

typedef struct {bool ok;float fail_s,vend,gmax_s,lat_s;float vmax,gmax,gmin,lat,air,drop,time;int drops,inv;} RunRes;
// Drives a train round the layout, feeling the load in the front, middle and back seats. Used for the live estimate and the final scores.
static RunRes track_run_from(const Track*k,int style,int cars,float riders,float s,float v,float*vin){
  RunRes r={0};float dt=1/128.0f,peak=k->n?track_smp(k,s)->p.y:0,low=peak;bool down=false;float gs[3]={1,1,1},ls[3]={0};
  if(k->n<3)return r;
  float end=k->closed?k->len+.2f:k->len;
  for(int i=0;i<128*400;i++){
    float s0=s,d=train_step(k,style,cars,riders,&s,&v,dt,-1);r.time+=dt;
    if(vin)for(int h=1;h<k->nhold;h++)if(s0<k->hold[h]-.85f&&s>=k->hold[h]-.85f)vin[h]=v;
    if(v<=0.03f||d<=0){r.fail_s=s;return r;}
    if(s>=end)break;
    float mid=s-(cars-1)*CARLEN*.5f;if(mid<0)mid=0;
    if(v>r.vmax)r.vmax=v;
    for(int c=0;c<3;c++){float a,l,q=s-(cars-1)*CARLEN*c*.5f;if(q<0){if(!k->closed)continue;q+=k->len;}gforce(k,q,v,&a,&l);gs[c]+=(a-gs[c])*.10f;ls[c]+=(l-ls[c])*.10f; // ~0.08 s smoothing
      if(gs[c]>r.gmax){r.gmax=gs[c];r.gmax_s=q;}if(gs[c]<r.gmin)r.gmin=gs[c];if(fabsf(ls[c])>r.lat){r.lat=fabsf(ls[c]);r.lat_s=q;}
      if(c==1&&gs[c]<.05f)r.air+=dt;}
    float y=track_smp(k,mid)->p.y;
    if(!down){if(y>peak)peak=y;else if(y<peak-.5f){down=true;low=y;}}
    else{if(y<low)low=y;else if(y>low+.5f){if(peak-low>r.drop)r.drop=peak-low;if(peak-low>1)r.drops++;down=false;peak=y;}}
  }
  if(down){if(peak-low>r.drop)r.drop=peak-low;if(peak-low>1)r.drops++;}
  r.ok=s>=end;r.fail_s=s;r.vend=v;r.vmax*=MPT;r.drop*=MPT;return r;
}
static RunRes track_run(const Track*k,int style,int cars,float riders){return track_run_from(k,style,cars,riders,k->station,.9f,0);}
// Hardest braking the station needs to stop a train arriving at this speed, in g.
static float station_brake(const Track*k,float v){return k->nhold?v*v/(2*MAXI(k->hold[0]-.2f,.5f))/GRAV:0;}
// Keep only the holding points that really work: trains arrive slowly enough to stop, fit between them, and can
// get home from a standstill, empty or full. Returns how many block brakes were left out.
static int track_vet(Track*k,int style,int cars){
  if(!k->closed||k->nhold<2)return 0;
  float vin[40]={0},gap=cars*CARLEN+1,keep[40];int n=1,dead=0;keep[0]=k->hold[0];track_run_from(k,style,cars,cars*4*92.f,k->station,.9f,vin);
  for(int h=1;h<k->nhold;h++){float s=k->hold[h];bool ok=vin[h]*vin[h]/(2*.85f)<=STOP_G*GRAV&&s-keep[n-1]>=gap&&k->len+k->hold[0]-s>=gap;
    if(ok){phys_loss=1.15f;ok=track_run_from(k,style,cars,0,s,.3f,0).ok;phys_loss=1;}
    if(ok)ok=track_run_from(k,style,cars,cars*4*92.f,s,.3f,0).ok;
    if(ok)keep[n++]=s;else if(track_smp(k,s)->ty==P_BLOCK)dead++;}
  memcpy(k->hold,keep,sizeof(float)*n);k->nhold=n;return dead;
}
static void coaster_score(Ride*r,Coaster*c,float beauty){
  float V=c->vmax,H=c->drop,I=c->inv,L=c->len;
  r->thrill=.7f+V*.105f+MINI(H,50)*.045f+c->air*.24f+I*.62f+MINI(L,1000)*.0016f+MINI(c->drops,10)*.07f+beauty;
  r->force=.5f+V*.075f+H*.018f+MAXI(0,c->gmax-2.6f)*1.15f+MAXI(0,-c->gmin)*1.1f+MAXI(0,c->lat-.8f)*1.7f+I*.22f;
  r->queasy=.3f+V*.03f+c->lat*1.15f+I*.38f+MAXI(0,c->gmax-2)*.4f+(c->style==1?.4f:0);
  if(L<160)r->thrill*=.5f+.5f*L/160;
  if(r->force>9.5f)r->thrill*=clampf(1-(r->force-9.5f)*.16f,.25f,1);   // too rough to enjoy
  if(c->style==1)r->thrill*=1.06f;
  r->thrill=clampf(r->thrill,.2f,10);r->force=clampf(r->force,.2f,14);r->queasy=clampf(r->queasy,.1f,12);
}
static int piece_cost(const Piece*p,int style){
  float base=style==1?1500:style==2?1100:1900,l=piece_len(p),h=MAXI(0,p->hy*.25f-tile_low(clampi(p->hx/2,0,MAPN-1),clampi(p->hz/2,0,MAPN-1)));
  float c=l*base*(1+h*.09f);
  if(p->type==P_LOOP)c+=26000;
  if(p->type==P_CORK)c+=18000;
  if(p->type==P_BOOST)c+=9000;
  if(p->type==P_BRAKE||p->type==P_BLOCK)c+=2500;
  if(p->flags&PF_CHAIN)c+=1200;
  return (int)(c/100)*100;
}

static void coaster_cursor(const Coaster*c,s16*hx,s16*hz,s16*hy,u8*d,s8*s){piece_end(&c->p[c->np-1],hx,hz,hy,d,s);}
static bool coaster_is_closed(const Coaster*c){
  if(c->np<6)return false;
  s16 x,z,y;u8 d;s8 s;coaster_cursor(c,&x,&z,&y,&d,&s);const Piece*p=&c->p[0];
  return x==p->hx&&z==p->hz&&y==p->hy&&d==p->dir&&s==0;
}
static bool piece_allowed(const Piece*p,int style){
  if(style==1&&(p->type==P_LOOP||p->type==P_CORK||p->type==P_BOOST))return false;
  if(style==2&&(p->type==P_LOOP||p->type==P_CORK||p->type==P_BOOST||abs(p->s0)>1||abs(p->s1)>1))return false;
  return true;
}

// ---- auto-finish: A* over (position, height, heading, slope) ------------
typedef struct {u64 key;int parent;float g;Piece p;u8 closed;} ANode;
typedef struct {float f;int n;} AHeap;
#define AMAX 150000   // no route that was ever found needed more than 100,000 steps
#define AHASH (1<<21)
static u64 akey(int x,int z,int y,int d,int s){return ((u64)(x&1023)<<40)|((u64)(z&1023)<<28)|((u64)(y&255)<<16)|((u64)d<<8)|(u64)(s+2);}
// Appends pieces to the coaster. Returns pieces added, or 0 if no route was found.
static int auto_route(int co,int lead){
  Coaster*c=&W->co[co];s16 x,z,y;u8 d;s8 sl;coaster_cursor(c,&x,&z,&y,&d,&sl);
  Piece hp=c->p[0];hp.hx-=2*lead*DX[hp.dir];hp.hz-=2*lead*DZ[hp.dir];const Piece*home=&hp;u64 goal=akey(home->hx,home->hz,home->hy,home->dir,0);
  ANode*N=malloc(sizeof(ANode)*AMAX);int*H=malloc(sizeof(int)*AHASH);memset(H,-1,sizeof(int)*AHASH);
  AHeap*Q=malloc(sizeof(AHeap)*AMAX*2);int nn=0,nq=0,res=0,found=-1;
  // state stored in node.p as the *start* of the next piece: hx,hz,hy,dir,s0
  #define HF(X,Z,Y) (1.15f*(.5f*(abs((X)-home->hx)+abs((Z)-home->hz)))+.55f*abs((Y)-home->hy)*.5f)
  #define HPUSH(ff,ii) do{int k_=nq++;AHeap e_={ff,ii};while(k_>0){int q_=(k_-1)/2;if(Q[q_].f<=e_.f)break;Q[k_]=Q[q_];k_=q_;}Q[k_]=e_;}while(0)
  N[nn]=(ANode){akey(x,z,y,d,sl),-1,0,{.hx=x,.hz=z,.hy=y,.dir=d,.s0=sl},0};
  H[(N[nn].key*0x9E3779B97F4A7C15ull)>>43]=nn;nn++;HPUSH(HF(x,z,y),0);
  while(nq&&nn<AMAX-64){
    int cur=Q[0].n;AHeap e=Q[--nq];int k=0;
    for(;;){int l=2*k+1;if(l>=nq)break;if(l+1<nq&&Q[l+1].f<Q[l].f)l++;if(Q[l].f>=e.f)break;Q[k]=Q[l];k=l;}Q[k]=e;
    if(N[cur].closed)continue;
    N[cur].closed=1;
    if(N[cur].key==goal){found=cur;break;}
    Piece b=N[cur].p,m[24];int nm=0;int s=b.s0;
    #define ST(a) do{Piece q_=b;q_.type=P_STRAIGHT;q_.s0=s;q_.s1=(a);m[nm++]=q_;}while(0)
    ST(s);
    if(s<2)ST(s+1);
    if(s>-2)ST(s-1);
    if(abs(s)<=1)for(int r=0;r<4;r++)for(int sd=-1;sd<=1;sd+=2){Piece q=b;q.type=P_TURN;q.s0=q.s1=s;q.rad=r;q.side=sd;q.flags=PF_BANK;m[nm++]=q;}
    #undef ST
    for(int i=0;i<nm;i++){
      Piece*q=&m[i];if(!piece_allowed(q,c->style))continue;
      s16 ex,ez,ey;u8 ed;s8 es;piece_end(q,&ex,&ez,&ey,&ed,&es);
      if(ex<2||ez<2||ex>MAPN*2-2||ez>MAPN*2-2||ey<0||ey>64)continue;
      int up=MAXI(0,ey-q->hy);float g=N[cur].g+piece_len(q)+(q->type==P_TURN?.4f+MAXI(0,2-q->rad)*.5f:0)+up*1.1f+(abs(q->s1)==2?.6f:0);
      u64 key=akey(ex,ez,ey,ed,es);u32 h=(u32)((key*0x9E3779B97F4A7C15ull)>>43);int f=-1;
      while(H[h]>=0){if(N[H[h]].key==key){f=H[h];break;}h=(h+1)&(AHASH-1);}
      if(f>=0&&(N[f].closed||N[f].g<=g))continue;
      if(piece_blocked(q,co))continue;
      if(f<0){f=nn++;N[f].key=key;N[f].closed=0;H[h]=f;}
      N[f].g=g;N[f].parent=cur;N[f].p=(Piece){.hx=ex,.hz=ez,.hy=ey,.dir=ed,.s0=es};
      N[f].p.type=q->type;N[f].p.side=q->side;N[f].p.rad=q->rad;N[f].p.flags=q->flags;
      HPUSH(g+HF(ex,ez,ey),f);
      if(nq>=AMAX*2-64)break;
    }
  }
  if(found>=0){
    int path[MAXPIECE],n=0;for(int k=found;N[k].parent>=0&&n<MAXPIECE;k=N[k].parent)path[n++]=k;
    int start=c->np;
    if(c->np+n<=MAXPIECE){
      bool good=true;
      for(int i=n-1;i>=0;i--){
        Piece q=N[path[i]].p,fr=N[N[path[i]].parent].p;s8 s1=q.s0;
        q.hx=fr.hx;q.hz=fr.hz;q.hy=fr.hy;q.dir=fr.dir;q.s0=fr.s0;q.s1=s1;
        if(piece_blocked(&q,co)){good=false;break;}
        c->p[c->np]=q;occ_add(co,c->np,&q);c->np++;
      }
      if(good)res=c->np-start;else c->np=start;
    }
  }
  free(N);free(H);free(Q);occ_rebuild();return res;
}
// Finds a route back to the station, with a run of brakes in front of it when there is room.
static int auto_finish(int co){
  Coaster*c=&W->co[co];int from=c->np;
  for(int lead=4;lead>=0;lead-=2){
    Piece b[4];bool ok=c->np+lead<MAXPIECE-1;
    for(int i=0;i<lead&&ok;i++){b[i]=c->p[0];b[i].type=P_BRAKE;b[i].flags=b[i].s0=b[i].s1=0;b[i].hx-=2*(lead-i)*DX[b[i].dir];b[i].hz-=2*(lead-i)*DZ[b[i].dir];if(piece_blocked(&b[i],co))ok=false;}
    if(!ok)continue;
    for(int i=0;i<lead;i++)occ_add(co,MAXPIECE,&b[i]);
    int n=auto_route(co,lead);
    if(n&&c->np+lead<MAXPIECE){memcpy(&c->p[c->np],b,sizeof(Piece)*lead);c->np+=lead;occ_rebuild();return c->np-from;}
    c->np=from;occ_rebuild();
  }
  return 0;
}
