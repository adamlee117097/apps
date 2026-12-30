// Park simulation: land, building, guests, staff, rides and money.
#include "world.h"
World*W;
static u8 chunk_dirty[NCH*NCH];static bool static_dirty=true,rides_dirty=true,path_dirty=true;
#define NF (MAXRIDE+1)
#define GATE_F MAXRIDE
static u16 (*fld)[MAPN*MAPN];static u32 fver[NF],pathver=1;   // shared route maps, one per destination
#define QTILES 200
typedef struct {s16 x[QTILES],z[QTILES];int n;s16 jx,jz;int exit;bool ok,exit_ok;} QPath;
static QPath qp[MAXRIDE];
static inline float rf(void){return (rng_next(&W->rng)>>8)/16777216.0f;}
static inline int ri(int n){return (int)(rng_next(&W->rng)%(u32)n);}
enum{SFX_CLICK,SFX_BUILD,SFX_CASH,SFX_BAD,SFX_CRUNCH,SFX_BELL,SFX_WHOOSH,SFX_SCREAM,SFX_FAN};
void sfx(int id,float vol);

static void news(int good,int x,int z,const char*f,...){
  char b[84];va_list a;va_start(a,f);vsnprintf(b,sizeof b,f,a);va_end(a);
  if(W->nnews&&!strcmp(W->news[0].s,b)&&W->day-W->news[0].day<12)return;
  memmove(&W->news[1],&W->news[0],sizeof(News)*(NNEWS-1));if(W->nnews<NNEWS)W->nnews++;
  News*n=&W->news[0];memset(n,0,sizeof*n);n->kind=1;n->good=good;n->x=x;n->z=z;n->day=W->day;memcpy(n->s,b,sizeof b);
}
static void mark(int x,int z){for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)if(INMAP(x+i,z+j))chunk_dirty[(z+j)/CH*NCH+(x+i)/CH]=1;static_dirty=true;}
static void mark_all(void){memset(chunk_dirty,1,sizeof chunk_dirty);static_dirty=rides_dirty=path_dirty=true;}
static bool can_pay(s64 c){return W->sandbox||c<=0||W->cash>=c;}
static void pay(s64 c,int cat){W->cash-=c;W->led[0][cat]-=c;}
static void earn(s64 c,int cat){W->cash+=c;W->led[0][cat]+=c;}
#define BUILDMUL 4

// ---- land ---------------------------------------------------------------
static bool vtx_locked(int x,int z){for(int j=-1;j<=0;j++)for(int i=-1;i<=0;i++)if(INMAP(x+i,z+j)&&W->t[TIDX(x+i,z+j)].ride)return true;return false;}
// Sets corners to a height, easing neighbours so no edge is steeper than one step.
// lock=false is used only while building a brand new world.
static const char*land_set(int x0,int z0,int x1,int z1,int h,bool commit,int*cost,bool lock){
  static s8 v[MAPN+1][MAPN+1];static int qu[(MAPN+1)*(MAPN+1)*4];int a=0,b=0,n=0;
  if(h<0||h>24)return "That is as far as the land goes";
  memcpy(v,W->vh,sizeof v);
  #define SETV(X,Z,H) do{v[Z][X]=(H);qu[b++]=(Z)*(MAPN+1)+(X);}while(0)
  for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++)if(v[z][x]!=h)SETV(x,z,h);
  while(a<b){
    int q=qu[a++],x=q%(MAPN+1),z=q/(MAPN+1);
    if(lock&&v[z][x]!=W->vh[z][x]&&vtx_locked(x,z))return "A building next door is in the way";
    for(int k=0;k<4;k++){int nx=x+DX[k],nz=z+DZ[k];if(nx<0||nz<0||nx>MAPN||nz>MAPN)continue;int d=v[nz][nx]-v[z][x];
      if(d>1||d<-1){if(nx>=x0&&nx<=x1&&nz>=z0&&nz<=z1)return "Too steep here";if(b>=COUNT(qu)-4)return "Too much land to move";SETV(nx,nz,v[z][x]+(d>0?1:-1));}}
  }
  #undef SETV
  for(int z=0;z<=MAPN;z++)for(int x=0;x<=MAPN;x++)if(v[z][x]!=W->vh[z][x])n+=abs(v[z][x]-W->vh[z][x]);
  if(lock)for(int i=0;i<b;i++){int x=qu[i]%(MAPN+1),z=qu[i]/(MAPN+1);
    for(int j=-1;j<=0;j++)for(int k=-1;k<=0;k++){int tx=x+k,tz=z+j;if(!INMAP(tx,tz))continue;int top=MAXI(MAXI(v[tz][tx],v[tz][tx+1]),MAXI(v[tz+1][tx],v[tz+1][tx+1]));
      float clr=W->t[TIDX(tx,tz)].kind?.74f:.2f;if(track_low_over(tx,tz)<top*STEP+clr)return "Coaster track is in the way";
      if(W->t[TIDX(tx,tz)].kind){int lo=MINI(MINI(v[tz][tx],v[tz][tx+1]),MINI(v[tz+1][tx],v[tz+1][tx+1]));if(lo<W->water)return "That would flood a path";}}}
  if(cost)*cost=n*900;
  if(commit){memcpy(W->vh,v,sizeof v);for(int i=0;i<b;i++){int x=qu[i]%(MAPN+1),z=qu[i]/(MAPN+1);mark(clampi(x,0,MAPN-1),clampi(z,0,MAPN-1));mark(clampi(x-1,0,MAPN-1),clampi(z-1,0,MAPN-1));}
    for(int i=0;i<b;i++){int x=qu[i]%(MAPN+1),z=qu[i]/(MAPN+1);for(int j=-1;j<=0;j++)for(int k=-1;k<=0;k++)if(INMAP(x+k,z+j)&&tile_wet(x+k,z+j))W->t[TIDX(x+k,z+j)].scen=0;}}
  return 0;
}

// ---- paths --------------------------------------------------------------
#define LINKS(t) ((t)->var&15)
static int bits4(int v){return (v&1)+(v>>1&1)+(v>>2&1)+(v>>3&1);}
static const char*path_check(int x,int z){
  if(!INMAP(x,z)||x<1||z<0||x>=MAPN-1||z>=MAPN-1)return "Off the edge of the park";
  Tile*t=&W->t[TIDX(x,z)];
  if(t->ride)return "Something is built here";
  if(tile_wet(x,z))return "Paths cannot cross water";
  if(track_low_over(x,z)<tile_top(x,z)+.74f)return "Coaster track is too low here";
  return 0;
}
static int path_price(int x,int z,int kind){Tile*t=&W->t[TIDX(x,z)];return t->kind==kind?0:kind==K_QUEUE?1200:1000;}
static void path_put(int x,int z,int kind){
  Tile*t=&W->t[TIDX(x,z)];if(t->kind==kind)return;
  if(t->kind==K_QUEUE)for(int k=0;k<4;k++)if(INMAP(x+DX[k],z+DZ[k]))W->t[TIDX(x+DX[k],z+DZ[k])].var&=~(1<<((k+2)&3));
  t->kind=kind;t->scen=0;t->var=0;if(kind!=K_PATH)t->furn=0;
  if(kind==K_NONE)t->furn=t->litter=t->mess=0;
  mark(x,z);path_dirty=true;
}
static void queue_link(int x,int z,int nx,int nz){
  for(int k=0;k<4;k++)if(x+DX[k]==nx&&z+DZ[k]==nz){W->t[TIDX(x,z)].var|=1<<k;W->t[TIDX(nx,nz)].var|=1<<((k+2)&3);mark(x,z);mark(nx,nz);path_dirty=true;}
}
// Lay a stroke of path. Queue tiles remember which neighbour they lead to, so snaking queues work.
static void front_of(const Ride*r,int bx,int bz,int*x,int*z);
// Walks the queue line a tile belongs to: how long it is, and whether it starts at a ride's entrance.
static void queue_line(int x,int z,bool*ent){
  static u8 seen[MAPN*MAPN];static int st[MAPN*MAPN];int n=0,a=0;memset(seen,0,sizeof seen);*ent=false;st[n++]=TIDX(x,z);seen[st[0]]=1;
  while(a<n){int i=st[a++],cx=i%MAPN,cz=i/MAPN;for(int k=0;k<4;k++)if(LINKS(&W->t[i])>>k&1){int nx=cx+DX[k],nz=cz+DZ[k];if(INMAP(nx,nz)&&W->t[TIDX(nx,nz)].kind==K_QUEUE&&!seen[TIDX(nx,nz)]){seen[TIDX(nx,nz)]=1;st[n++]=TIDX(nx,nz);}}}
  for(int i=0;i<MAXRIDE;i++){const Ride*r=&W->ride[i];if(!r->used||RT[r->type].kind==RK_STALL)continue;int fx,fz;front_of(r,r->ex,r->ez,&fx,&fz);if(INMAP(fx,fz)&&seen[TIDX(fx,fz)])*ent=true;}
}
static void path_stroke(const s16*xs,const s16*zs,int n,int kind){
  for(int i=0;i<n;i++)path_put(xs[i],zs[i],kind);
  if(kind!=K_QUEUE)return;
  for(int i=1;i<n;i++)queue_link(xs[i-1],zs[i-1],xs[i],zs[i]);
  for(int e=0;e<2;e++){int i=e?n-1:0,x=xs[i],z=zs[i];Tile*t=&W->t[TIDX(x,z)];if(bits4(LINKS(t))>1)continue;
    for(int k=0;k<4;k++){int nx=x+DX[k],nz=z+DZ[k];if(!INMAP(nx,nz))continue;Tile*o=&W->t[TIDX(nx,nz)];bool mine=false;for(int j=0;j<n;j++)if(xs[j]==nx&&zs[j]==nz)mine=true;
      if(mine||o->kind!=K_QUEUE||bits4(LINKS(o))>1)continue;
      // never join two rides' queues; beside a path, only carry a queue straight on: a sideways join there is the queue next door
      bool a,b,path=false;queue_line(x,z,&a);queue_line(nx,nz,&b);for(int q=0;q<4;q++)if(INMAP(x+DX[q],z+DZ[q])&&W->t[TIDX(x+DX[q],z+DZ[q])].kind==K_PATH)path=true;
      for(int q=0;q<4;q++)if(INMAP(nx+DX[q],nz+DZ[q])&&W->t[TIDX(nx+DX[q],nz+DZ[q])].kind==K_PATH)path=true;
      int fx=nx+DX[k],fz=nz+DZ[k];bool straight=LINKS(o)?LINKS(o)>>k&1:INMAP(fx,fz)&&W->t[TIDX(fx,fz)].part==PART_ENT;
      if((a&&b)||(path&&!straight))continue;
      {queue_link(x,z,nx,nz);break;}}}
}
static void front_of(const Ride*r,int bx,int bz,int*x,int*z){int ox,oz;rot_off(r->rot,0,-1,&ox,&oz);*x=bx+ox;*z=bz+oz;}
static void trace_queue(int ri_){
  Ride*r=&W->ride[ri_];QPath*q=&qp[ri_];memset(q,0,sizeof*q);if(!r->used)return;
  int x,z;front_of(r,r->ex,r->ez,&x,&z);if(!INMAP(x,z))return;
  Tile*t=&W->t[TIDX(x,z)];
  if(RT[r->type].kind==RK_STALL)q->exit_ok=true;
  else{int ex,ez;front_of(r,r->xx,r->xz,&ex,&ez);q->exit_ok=INMAP(ex,ez)&&W->t[TIDX(ex,ez)].kind==K_PATH;q->exit=q->exit_ok?TIDX(ex,ez):0;}
  if(t->kind==K_PATH){q->jx=x;q->jz=z;q->ok=true;return;}
  if(t->kind!=K_QUEUE)return;
  int from=-1;
  while(q->n<QTILES){
    q->x[q->n]=x;q->z[q->n]=z;q->n++;t=&W->t[TIDX(x,z)];int nk=-1;
    for(int k=0;k<4;k++)if(k!=from&&(LINKS(t)>>k&1)){int nx=x+DX[k],nz=z+DZ[k];bool seen=false;for(int i=0;i<q->n;i++)if(q->x[i]==nx&&q->z[i]==nz)seen=true;if(!seen&&INMAP(nx,nz)&&W->t[TIDX(nx,nz)].kind==K_QUEUE){nk=k;break;}}
    if(nk<0)break;
    x+=DX[nk];z+=DZ[nk];from=(nk+2)&3;
  }
  for(int k=0;k<4;k++){int nx=x+DX[k],nz=z+DZ[k];if(INMAP(nx,nz)&&W->t[TIDX(nx,nz)].kind==K_PATH){q->jx=nx;q->jz=nz;q->ok=true;return;}}
}
static float qlen(int r){return qp[r].n?qp[r].n+.6f:1.0f;}
static int qcap(int r){return MINI(QUEMAX,(int)(qlen(r)/.2f));}
// Point at a distance along the queue, measured from the entrance.
static void qpoint(int ri_,float s,float*x,float*z){
  Ride*r=&W->ride[ri_];QPath*q=&qp[ri_];int fx,fz;front_of(r,r->ex,r->ez,&fx,&fz);
  float px=r->ex+.5f+(fx-r->ex)*.45f,pz=r->ez+.5f+(fz-r->ez)*.45f;
  int m=MAXI(q->n,0);
  for(int i=0;i<=m;i++){
    float nx,nz;if(i<m){nx=q->x[i]+.5f;nz=q->z[i]+.5f;}else{nx=q->jx+.5f;nz=q->jz+.5f;}
    float l=fabsf(nx-px)+fabsf(nz-pz);if(s<=l||i==m){float f=l>0?clampf(s/l,0,1):0;*x=lerpf(px,nx,f);*z=lerpf(pz,nz,f);return;}
    s-=l;px=nx;pz=nz;
  }
}
static void field_build(int f){
  static int qu[MAPN*MAPN];u16*d=fld[f];memset(d,0xFF,sizeof(u16)*MAPN*MAPN);fver[f]=pathver;int a=0,b=0,gx,gz;
  if(f==GATE_F){gx=W->gatex;gz=W->gatez;}else{if(!W->ride[f].used||!qp[f].ok)return;gx=qp[f].jx;gz=qp[f].jz;}
  if(!is_walk(gx,gz))return;
  d[TIDX(gx,gz)]=0;qu[b++]=TIDX(gx,gz);
  while(a<b){int c=qu[a++],x=c%MAPN,z=c/MAPN;u16 v=d[c]+1;for(int k=0;k<4;k++){int nx=x+DX[k],nz=z+DZ[k];if(!INMAP(nx,nz))continue;int n=TIDX(nx,nz);if(W->t[n].kind==K_PATH&&d[n]>v){d[n]=v;qu[b++]=n;}}}
}
static inline u16*field(int f){if(fver[f]!=pathver)field_build(f);return fld[f];}
static void paths_update(void){if(!path_dirty)return;path_dirty=false;pathver++;for(int i=0;i<MAXRIDE;i++)trace_queue(i);
  for(int i=0;i<MAXCOAST;i++)if(W->co[i].used){rides_dirty=static_dirty=true;break;}}   // supports keep clear of paths, so they may need to move

// ---- rides --------------------------------------------------------------
static int ride_tiles(int type,int x,int z,int rot,s16*tx,s16*tz,u8*part){
  const RideType*r=&RT[type];int n=0,ox,oz;
  for(int j=0;j<r->d;j++)for(int i=0;i<r->w;i++){rot_off(rot,i,j,&ox,&oz);tx[n]=x+ox;tz[n]=z+oz;part[n++]=PART_BODY;}
  if(r->kind!=RK_STALL){rot_off(rot,r->ent,-1,&ox,&oz);tx[n]=x+ox;tz[n]=z+oz;part[n++]=PART_ENT;rot_off(rot,r->ext,-1,&ox,&oz);tx[n]=x+ox;tz[n]=z+oz;part[n++]=PART_EXIT;}
  return n;
}
static int ride_level(int n,const s16*tx,const s16*tz){int s=0,c=0;for(int i=0;i<n;i++)if(INMAP(tx[i],tz[i])){s+=W->vh[tz[i]][tx[i]]+W->vh[tz[i]+1][tx[i]+1];c+=2;}return c?MAXI((s+c/2)/c,W->water):0;}
// Level every footprint tile to h. Works tile by tile so L-shaped footprints stay tidy.
static const char*ride_ground(int n,const s16*tx,const s16*tz,int h,bool commit,int*cost){
  static s8 keep[MAPN+1][MAPN+1];memcpy(keep,W->vh,sizeof keep);int tot=0;const char*e=0;
  for(int pass=0;pass<3&&!e;pass++)for(int i=0;i<n&&!e;i++){int c=0;e=land_set(tx[i],tz[i],tx[i]+1,tz[i]+1,h,true,&c,true);tot+=c;}
  if(!e)for(int i=0;i<n;i++)if(W->vh[tz[i]][tx[i]]!=h||W->vh[tz[i]+1][tx[i]+1]!=h||W->vh[tz[i]][tx[i]+1]!=h||W->vh[tz[i]+1][tx[i]]!=h)e="The land is too steep here";
  if(e||!commit)memcpy(W->vh,keep,sizeof keep);
  *cost=tot;return e;
}
static const char*ride_check(int type,int x,int z,int rot,int*cost){
  s16 tx[40],tz[40];u8 pt[40];int n=ride_tiles(type,x,z,rot,tx,tz,pt);*cost=RT[type].cost*(RT[type].kind==RK_STALL?2:BUILDMUL);
  for(int i=0;i<n;i++){
    if(tx[i]<1||tz[i]<1||tx[i]>=MAPN-1||tz[i]>=MAPN-1)return "Off the edge of the park";
    Tile*t=&W->t[TIDX(tx[i],tz[i])];if(t->ride)return "Something is built here";
    if(t->kind)return "A path is in the way";
  }
  int h=ride_level(n,tx,tz),lc=0;
  for(int i=0;i<n;i++)if(track_low_over(tx[i],tz[i])<h*STEP+(pt[i]==PART_BODY?RT[type].h:1.1f)+.2f)return "Coaster track is too low here";
  static bool sd;static u8 cd[NCH*NCH];sd=static_dirty;memcpy(cd,chunk_dirty,sizeof cd);
  const char*e=ride_ground(n,tx,tz,h,false,&lc);
  static_dirty=sd;memcpy(chunk_dirty,cd,sizeof cd);
  *cost+=lc;return e;
}
static int start_price(const Ride*r);
static int ride_place(int type,int x,int z,int rot){
  int cost;if(ride_check(type,x,z,rot,&cost)||!can_pay(cost))return -1;
  int id;for(id=0;id<MAXRIDE&&W->ride[id].used;id++);
  if(id==MAXRIDE)return -1;
  int co=-1;if(RT[type].kind==RK_COASTER){for(co=0;co<MAXCOAST&&W->co[co].used;co++);if(co==MAXCOAST)return -1;}
  s16 tx[40],tz[40];u8 pt[40];int n=ride_tiles(type,x,z,rot,tx,tz,pt),h=ride_level(n,tx,tz),lc;
  ride_ground(n,tx,tz,h,true,&lc);pay(cost,L_BUILD);
  Ride*r=&W->ride[id];memset(r,0,sizeof*r);r->used=1;r->type=type;r->rot=rot;r->x=x;r->z=z;r->h=h;r->built=W->day;r->reliab=100;r->mech=-1;r->spent=cost;
  r->price=RT[type].price;if(RT[type].kind==RK_FLAT){r->thrill=FR[type].thrill;r->force=FR[type].force;r->queasy=FR[type].queasy;r->price=start_price(r);}flat_init(type,&W->fl[id],W->tick*31+id*977+5);r->upkeep=RT[type].upkeep*3;r->sat=.6f;
  static const u8 CC[3][3]={{0,1,3},{3,4,4},{6,8,2}};if(co>=0)memcpy(r->col,CC[type-R_STEEL],3);
  int same=1;for(int i=0;i<MAXRIDE;i++)if(i!=id&&W->ride[i].used&&W->ride[i].type==type)same++;
  if(same>1)snprintf(r->name,sizeof r->name,"%s %d",RT[type].name,same);else snprintf(r->name,sizeof r->name,"%s",RT[type].name);
  for(int i=0;i<n;i++){Tile*t=&W->t[TIDX(tx[i],tz[i])];memset(t,0,sizeof*t);t->ride=id+1;t->part=pt[i];if(pt[i]==PART_ENT){r->ex=tx[i];r->ez=tz[i];}if(pt[i]==PART_EXIT){r->xx=tx[i];r->xz=tz[i];}mark(tx[i],tz[i]);}
  if(RT[type].kind==RK_STALL){r->ex=r->xx=x;r->ez=r->xz=z;r->state=RS_OPEN;}
  else{ // first queue and exit tiles come with the ride
    int fx,fz;front_of(r,r->ex,r->ez,&fx,&fz);if(!path_check(fx,fz)&&!W->t[TIDX(fx,fz)].kind){s16 a=fx,b=fz;path_stroke(&a,&b,1,K_QUEUE);}
    front_of(r,r->xx,r->xz,&fx,&fz);if(!path_check(fx,fz)&&!W->t[TIDX(fx,fz)].kind)path_put(fx,fz,K_PATH);
  }
  if(co>=0){
    Coaster*c=&W->co[co];memset(c,0,sizeof*c);c->used=1;c->style=type-R_STEEL;c->cars=train_cars(c->style);c->trains=1;r->coaster=co+1;
    int d=(rot+1)&3;for(int i=0;i<RT[type].w;i++){int ox,oz;rot_off(rot,i,0,&ox,&oz);Piece p={.type=P_STATION,.dir=d};
      p.hx=2*(x+ox)+1-DX[d];p.hz=2*(z+oz)+1-DZ[d];p.hy=h*2+1;c->p[c->np++]=p;}
    occ_rebuild();track_build(&TK[co],c->p,c->np,false);
  }
  rides_dirty=static_dirty=path_dirty=true;return id;
}
static void guest_free_from_ride(int g,int x,int z);
static float rider_kg(int g);
// A guest steps out of the line where they stand, or just outside the booth if they were already in it.
static void queue_out(int id,int gi){
  Ride*r=&W->ride[id];Guest*g=&W->g[gi];g->state=G_WALK;g->dest=g->ride=-1;g->timer=0;g->stray=0;g->tx=(s16)floorf(g->x);g->tz=(s16)floorf(g->z);g->dx=g->x;g->dz=g->z;
  if(!INMAP(g->tx,g->tz)||W->t[TIDX(g->tx,g->tz)].kind==K_NONE){int x,z;front_of(r,r->ex,r->ez,&x,&z);guest_free_from_ride(gi,x,z);}
}
static void queue_leave(int id,int gi){
  Ride*r=&W->ride[id];for(int i=0;i<r->nq;i++)if(r->q[i]==gi){memmove(r->q+i,r->q+i+1,sizeof(s16)*(r->nq-1-i));r->nq--;break;}
  queue_out(id,gi);
}
static void ride_eject(int id){
  Ride*r=&W->ride[id];int x,z;front_of(r,r->xx,r->xz,&x,&z);
  for(int i=0;i<r->nr;i++)guest_free_from_ride(r->rider[i],x,z);
  r->nr=0;r->timer=0;
  for(int i=0;i<r->nq;i++)queue_out(id,r->q[i]);
  r->nq=0;
  if(r->coaster){Coaster*c=&W->co[r->coaster-1];for(int t=0;t<MAXTRAIN;t++){for(int i=0;i<c->tr[t].nr;i++)if(c->tr[t].rider[i]>=0)guest_free_from_ride(c->tr[t].rider[i],x,z);c->tr[t].nr=0;}}
}
static void ride_remove(int id){
  Ride*r=&W->ride[id];if(!r->used)return;
  ride_eject(id);
  for(int i=0;i<W->ng;i++)if(W->g[i].used){Guest*g=&W->g[i];g->rode&=~(1ull<<id);if(g->dest==id)g->dest=-1;if(g->tride==id)g->tride=-1;if(g->state==G_SHOP&&g->ride==id){g->state=G_WALK;g->ride=-1;g->timer=0;}}
  for(int i=0;i<MAPN*MAPN;i++)if(W->t[i].ride==id+1){memset(&W->t[i],0,sizeof(Tile));mark(i%MAPN,i/MAPN);}
  s64 back=RT[r->type].cost*(RT[r->type].kind==RK_STALL?2:BUILDMUL)/2;
  if(r->coaster){Coaster*c=&W->co[r->coaster-1];for(int i=RT[r->type].w;i<c->np;i++)back+=piece_cost(&c->p[i],c->style)/2;c->used=0;c->np=0;TK[r->coaster-1].n=0;occ_rebuild();}
  earn(back,L_BUILD);r->used=0;rides_dirty=static_dirty=path_dirty=true;
}
static int start_price(const Ride*r);
static float ride_beauty(const Ride*r){float s=0;int n=0;for(int j=-4;j<=6;j+=2)for(int i=-4;i<=6;i+=2)if(INMAP(r->x+i,r->z+j)){s+=W->beauty[TIDX(r->x+i,r->z+j)];n++;}return n?clampf(s/n*.6f,0,.9f):0;}
static void coaster_reset_trains(int co){
  Coaster*c=&W->co[co];Track*k=&TK[co];int mx=MAXI(1,k->nhold-1);c->trains=clampi(c->trains,1,MINI(MAXTRAIN,mx));
  for(int t=0;t<MAXTRAIN;t++){Train*q=&c->tr[t];memset(q,0,sizeof*q);if(!k->n||t>=c->trains)continue;q->s=q->ps=t==0?k->hold[0]:k->hold[k->nhold-t];q->state=t==0?TR_LOAD:TR_RUN;}
}
// Rebuild geometry after an edit; if the circuit is complete, drive it and score it.
static void coaster_changed(int ride){
  Ride*r=&W->ride[ride];int co=r->coaster-1;Coaster*c=&W->co[co];
  c->closed=coaster_is_closed(c);track_build(&TK[co],c->p,c->np,c->closed);occ_rebuild();
  c->ok=c->failed=c->deadblocks=0;c->inv=0;for(int i=0;i<c->np;i++)if(c->p[i].type==P_LOOP||c->p[i].type==P_CORK)c->inv++;
  if(c->closed){
    // It must get round empty (light trains lose speed fastest) with a safety margin on friction; ratings use a full train.
    phys_loss=1.15f;RunRes e=track_run(&TK[co],c->style,c->cars,0);phys_loss=1;RunRes q=track_run(&TK[co],c->style,c->cars,c->cars*4*70.f);if(!e.ok){q.ok=false;q.fail_s=e.fail_s;}c->failed=!q.ok;if(q.ok&&station_brake(&TK[co],q.vend)>STOP_G){q.ok=false;q.fail_s=TK[co].len-.5f;c->failed=2;}c->ok=q.ok;c->fail_s=q.fail_s;
    if(c->ok)c->deadblocks=track_vet(&TK[co],c->style,c->cars);
    c->vmax=q.vmax;c->gmax=q.gmax;c->gmin=q.gmin;c->lat=q.lat;c->air=q.air;c->drop=q.drop;c->time=q.time;c->drops=q.drops;c->len=TK[co].len*MPT;
    if(q.ok){coaster_score(r,c,ride_beauty(r));if(!r->riders&&(r->value==0?r->price==RT[r->type].price:r->price==(int)r->value)){r->price=start_price(r);r->value=r->price;}}   // value: the last price suggested; one the player chose is left alone
    coaster_reset_trains(co);
  }
  if(!c->ok&&r->state==RS_OPEN){ride_eject(ride);r->state=RS_CLOSED;}
  // plants under low track are cleared
  for(int i=0;i<c->np;i++){Cell cl[64];int n=piece_cells(&c->p[i],cl,64);for(int j=0;j<n;j++)if(INMAP(cl[j].x,cl[j].z)){Tile*t=&W->t[TIDX(cl[j].x,cl[j].z)];if(t->scen&&cl[j].y0<tile_low(cl[j].x,cl[j].z)+SCEN[t->scen].h+.3f){t->scen=0;mark(cl[j].x,cl[j].z);}}}
  rides_dirty=static_dirty=true;
}
static const char*ride_can_open(int id){
  Ride*r=&W->ride[id];paths_update();
  if(r->coaster){Coaster*c=&W->co[r->coaster-1];if(!c->closed)return "Finish the circuit first";if(!c->ok)return c->failed==2?"The train is too fast for the station. Add brakes before it":"The train stalls before it gets home";}
  if(!qp[id].ok)return RT[r->type].kind==RK_STALL?"Needs a path in front":"Connect the queue to a path";
  if(!qp[id].exit_ok)return "The exit needs a path";
  if(field(GATE_F)[TIDX(qp[id].jx,qp[id].jz)]==0xFFFF)return "The path does not reach the park gate";
  if(RT[r->type].kind!=RK_STALL&&field(GATE_F)[qp[id].exit]==0xFFFF)return "The exit path does not reach the park gate";
  return 0;
}
static bool ride_open(int id){if(ride_can_open(id))return false;Ride*r=&W->ride[id];if(r->state==RS_CLOSED){r->state=r->broken?RS_BROKEN:RS_OPEN;r->mech=-1;if(r->coaster)coaster_reset_trains(r->coaster-1);}return true;}
// Everyone sitting in a ride that has stopped working gets off. Trains out on the track finish their lap first.
static void ride_break(int id){
  Ride*r=&W->ride[id];int x,z;front_of(r,r->xx,r->xz,&x,&z);r->state=RS_BROKEN;r->broken=1;r->breaks++;r->mech=-1;
  if(!r->run){for(int i=0;i<r->nr;i++)guest_free_from_ride(r->rider[i],x,z);r->nr=0;r->timer=0;}
  if(r->coaster){Coaster*c=&W->co[r->coaster-1];for(int t=0;t<c->trains;t++){Train*q=&c->tr[t];if(q->state==TR_LOAD){for(int i=0;i<q->nr;i++)guest_free_from_ride(q->rider[i],x,z);q->nr=0;q->timer=0;}}}
}
static void ride_close(int id){ride_eject(id);if(W->ride[id].run)flat_init(W->ride[id].type,&W->fl[id],W->tick+id);W->ride[id].state=RS_CLOSED;W->ride[id].run=0;if(W->ride[id].coaster)coaster_reset_trains(W->ride[id].coaster-1);}

static void beauty_update(void){
  int at=W->bat; // one band per call keeps the cost flat
  for(int z=at;z<at+8;z++)for(int x=0;x<MAPN;x++){float s=0;for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++)if(INMAP(x+i,z+j)){Tile*t=&W->t[TIDX(x+i,z+j)];s+=SCEN[t->scen].beauty/(1+abs(i)+abs(j));if(t->litter)s-=.25f;if(t->mess)s-=.4f;}W->beauty[TIDX(x,z)]=clampf(s*.35f,-1,1.6f);}
  W->bat=(at+8)%MAPN;
}

// ---- guests -------------------------------------------------------------
enum{TH_NONE,TH_FUN,TH_THRILL,TH_HUNGRY,TH_THIRSTY,TH_LOO,TH_TIRED,TH_QUEASY,TH_DEAR,TH_SCARY,TH_TAME,TH_QUEUE,TH_LITTER,TH_PRETTY,TH_LOST,TH_BROKE,TH_HOME,TH_BARGAIN,TH_BROKEN,TH_TASTY,TH_MESS,TH_RAIN,TH_N};
static const char*THOUGHT[TH_N]={"Just looking around","%s was fun","%s was incredible!","I'm hungry","I could do with a drink","I need a restroom","My feet hurt","I feel a bit sick","I'm not paying that for %s","%s looks too much for me","%s looks a bit tame","The queue for %s is too long","This place needs a sweep","It's lovely here","I can't find my way","I'm out of money","Time to head home","%s is great value","%s broke down. Typical","That hit the spot","Watch your step. Ugh","I'm getting soaked"};
static const s8 THGOOD[TH_N]={0,1,1,-1,-1,-1,-1,-1,-1,0,0,-1,-1,1,-1,0,0,1,-1,1,-1};
static void think(Guest*g,int t,int ride){g->thought=t;g->tride=ride;g->ttime=0;}
static const char*FIRST[40]={"Ada","Bo","Cleo","Dev","Esme","Finn","Gus","Hana","Ivo","Juno","Kit","Lena","Milo","Nia","Otis","Pia","Quin","Rafi","Sora","Tess","Uma","Vik","Wren","Xan","Yara","Zed","Aiko","Bram","Cruz","Dara","Elio","Fern","Gwen","Hugo","Iris","Jae","Kofi","Luz","Mara","Noor"};
static void guest_name(const Guest*g,char*b,int n){snprintf(b,n,"%s %c.",FIRST[g->seed%40],'A'+(g->seed/40)%26);}
static void guest_free_from_ride(int gi,int x,int z){
  Guest*g=&W->g[gi];g->state=G_WALK;g->dest=-1;g->ride=-1;g->tx=x;g->tz=z;g->x=g->px=g->dx=x+.5f;g->z=g->pz=g->dz=z+.5f;g->dir=ri(4);g->timer=0;g->stray=0;
}
static int guest_spawn(void){
  int i;for(i=0;i<W->ng&&W->g[i].used;i++);
  if(i==MAXGUEST)return -1;
  if(i==W->ng)W->ng++;
  Guest*g=&W->g[i];memset(g,0,sizeof*g);g->used=1;g->seed=rng_next(&W->rng);g->tx=W->gatex;g->tz=W->gatez;
  g->x=g->px=W->gatex+.2f+.6f*rf();g->z=g->pz=-.3f;g->dx=g->x;g->dz=W->gatez+.5f;g->speed=.62f+.25f*rf();g->lane=ri(9)-4;g->dest=g->ride=g->tride=-1;
  g->shirt=ri(12);g->pants=ri(5);g->skin=ri(6);g->hair=ri(6);g->hat=ri(5)==0;g->cash=3000+ri(9000);g->pref=1.4f+rf()*4.2f+rf()*4.0f;
  g->happy=.62f+.2f*rf();g->hunger=.1f+.3f*rf();g->thirst=.1f+.3f*rf();g->bladder=.2f*rf();g->energy=.8f+.2f*rf();g->state=G_WALK;
  int fee=W->gatefee;if(fee){fee=MINI(fee,g->cash);g->cash-=fee;g->spent+=fee;earn(fee,L_GATE);}
  W->guests++;W->total_guests++;return i;
}
static void guest_gone(Guest*g){g->used=0;W->guests--;}
static float fair_value(const Ride*r){float age=clampf((W->day-r->built)/4000.0f,0,.3f);return (150+r->thrill*130)*(1-age);}
static int start_price(const Ride*r){return (int)(fair_value(r)*.85f/10)*10;}
static float fair_stall(int type){return type==S_SPUDS?520:type==S_FIZZ?380:type==S_FROST?430:type==S_BALLOON?450:type==S_LOO?90:type==S_AID?0:300;}
// Open, reachable, and with a way out: guests are never sent on a ride whose exit leads nowhere.
static bool ride_ready(int i){return W->ride[i].used&&W->ride[i].state==RS_OPEN&&qp[i].ok&&(RT[W->ride[i].type].kind==RK_STALL||(qp[i].exit_ok&&field(GATE_F)[qp[i].exit]!=0xFFFF));}
static int find_stall(Guest*g,int type,int type2){
  int best=-1,bd=1<<30;int here=TIDX(g->tx,g->tz);
  for(int i=0;i<MAXRIDE;i++)if(ride_ready(i)&&(W->ride[i].type==type||W->ride[i].type==type2)){
    int d=field(i)[here];if(d==0xFFFF)continue;
    if(W->ride[i].price>g->cash||W->ride[i].price>fair_stall(W->ride[i].type)*(1.15f+.5f*rf())){think(g,TH_DEAR,i);continue;}
    if(d<bd){bd=d;best=i;}}
  return best;
}
// Last resort for someone the park has walled in: a member of staff walks them to the gate.
static void guest_rescue(Guest*g){g->tx=W->gatex;g->tz=W->gatez;g->x=g->px=g->dx=g->tx+.5f;g->z=g->pz=g->dz=g->tz+.5f;g->lost=0;g->stray=0;g->happy=MAXI(0,g->happy-.15f);}
static inline bool hands_free(const Guest*g){return g->item==0||g->item>=4;}   // a balloon does not stop anyone eating
static u8 ready[MAXRIDE];static int nready;   // rides worth considering, refreshed every tick
static void ready_update(void){nready=0;for(int i=0;i<MAXRIDE;i++)if(ride_ready(i)&&RT[W->ride[i].type].kind!=RK_STALL)ready[nready++]=i;}
static void guest_decide(Guest*g){
  int here=TIDX(g->tx,g->tz);
  if(g->dest==GATE_F)return;
  if(W->wet>.5f&&rf()<.02f)think(g,TH_RAIN,-1);
  if(g->energy<.10f||g->cash<150||g->happy<.12f){
    think(g,g->cash<150?TH_BROKE:TH_HOME,-1);g->dest=GATE_F;
    if(field(GATE_F)[here]==0xFFFF){g->dest=-1;think(g,TH_LOST,-1);if(++g->lost>60)guest_rescue(g);}else g->lost=0;
    return;}
  int s=-1;
  if(g->bladder>.62f){s=find_stall(g,S_LOO,-1);if(s<0&&rf()<.3f)think(g,TH_LOO,-1);}
  if(s<0&&g->queasy>.6f)s=find_stall(g,S_AID,-1);
  if(s<0&&g->hunger>.62f&&hands_free(g)){s=find_stall(g,S_SPUDS,S_FROST);if(s<0&&rf()<.3f)think(g,TH_HUNGRY,-1);}
  if(s<0&&g->thirst>.6f&&hands_free(g)){s=find_stall(g,S_FIZZ,S_FROST);if(s<0&&rf()<.3f)think(g,TH_THIRSTY,-1);}
  if(s<0&&!g->item&&rf()<.03f)s=find_stall(g,S_BALLOON,-1);
  if(s>=0){g->dest=s;return;}
  if(g->queasy>.55f){if(rf()<.3f)think(g,TH_QUEASY,-1);return;}
  if(rf()>.55f)return;
  int best=-1;float bs=.35f;
  int look=MINI(7,nready),at=nready?ri(nready):0;
  for(int k=0;k<look;k++){
    int i=ready[(at+k)%nready];if(!ride_ready(i))continue;
    Ride*r=&W->ride[i];u16 d=field(i)[here];if(d==0xFFFF)continue;
    if(r->force>g->pref+2.8f){if(rf()<.2f)think(g,TH_SCARY,i);continue;}
    if(r->thrill<g->pref*.35f){if(rf()<.1f)think(g,TH_TAME,i);continue;}
    float v=fair_value(r);if(r->price>v*(1.0f+.5f*rf())||r->price>g->cash){if(rf()<.4f)think(g,TH_DEAR,i);continue;}
    if(r->nq>=qcap(i)-1){if(rf()<.15f)think(g,TH_QUEUE,i);continue;}
    float sc=(W->wet>.5f?(r->type==R_MANOR||r->type==R_BUMP?.5f:-.12f):0)+r->thrill*.22f-fabsf(r->force-g->pref)*.14f-r->price/v*.4f-d*.012f-(float)r->nq/MAXI(1,qcap(i))*.4f+((g->rode>>i)&1?-.35f:.25f)+rf()*.7f;
    if(sc>bs){bs=sc;best=i;}
  }
  if(best>=0)g->dest=best;
}
static bool walkable(int x,int z){return INMAP(x,z)&&W->t[TIDX(x,z)].kind==K_PATH;}
static void guest_step_to(Guest*g,int k){
  g->dir=k;g->tx+=DX[k];g->tz+=DZ[k];float o=g->lane*.075f; // keep to a personal lane
  g->dx=g->tx+.5f+DZ[k]*o+DX[k]*0;g->dz=g->tz+.5f-DX[k]*o;
}
static void drop_litter(Guest*g){if(ri(5)<2)return;Tile*t=&W->t[TIDX(g->tx,g->tz)];if(t->furn==F_BIN)return;bool near=false;for(int k=0;k<4;k++)if(INMAP(g->tx+DX[k],g->tz+DZ[k])&&W->t[TIDX(g->tx+DX[k],g->tz+DZ[k])].furn==F_BIN)near=true;if(near)return;if(t->litter<6&&t->kind==K_PATH){t->litter++;}}
static void guest_arrive(int gi){
  Guest*g=&W->g[gi];Tile*t=INMAP(g->tx,g->tz)?&W->t[TIDX(g->tx,g->tz)]:0;
  if(!t||t->kind!=K_PATH){ // path removed from under them, or standing in a cut-off queue
    for(int k=0;k<4;k++)if(walkable(g->tx+DX[k],g->tz+DZ[k])){g->stray=0;guest_step_to(g,k);return;}
    if(t&&t->kind==K_QUEUE&&LINKS(t)&&g->stray<220){ // follow the line one way, turning round only at its end
      int go=-1;for(int k=0;k<4;k++)if((LINKS(t)>>k&1)&&INMAP(g->tx+DX[k],g->tz+DZ[k])&&(go<0||k!=((g->dir+2)&3)))go=k;
      if(go>=0){g->stray++;guest_step_to(g,go);return;}}
    if(++g->lost>12||g->stray>=220)guest_rescue(g);
    g->timer=32;return;
  }
  // surroundings
  float b=W->beauty[TIDX(g->tx,g->tz)];g->happy=MINI(1,g->happy+b*.0035f);
  if(b>.8f&&ri(60)==0)think(g,TH_PRETTY,-1);
  if(t->mess){g->happy-=.012f;g->queasy+=.01f;if(ri(4)==0)think(g,TH_MESS,-1);}else if(t->litter>1){g->happy-=.005f;if(ri(8)==0)think(g,TH_LITTER,-1);}
  if(g->item==1||g->item==2||g->item==3){if(--g->litter==0){g->item=0;drop_litter(g);}}
  if(g->queasy>.72f&&ri(7)==0){t->mess=MINI(t->mess+1,3);g->queasy-=.35f;g->happy-=.05f;}
  g->happy=MAXI(0,g->happy);
  if(g->energy<.3f&&t->furn==F_BENCH&&g->dest!=GATE_F&&ri(2)){g->state=G_SIT;g->timer=32*8;think(g,TH_TIRED,-1);return;}
  if(g->dest<0)guest_decide(g);
  if(g->dest>=0){
    int f=g->dest;if(f<MAXRIDE&&!ride_ready(f)){g->dest=-1;}
    else{
      u16*d=field(f);u16 v=d[TIDX(g->tx,g->tz)];
      if(v==0xFFFF){g->dest=-1;}
      else if(v==0){
        if(f==GATE_F){g->state=G_LEAVE;g->dx=g->tx+.5f;g->dz=-.4f;g->dir=2;return;}
        Ride*r=&W->ride[f];
        if(RT[r->type].kind==RK_STALL){g->state=G_SHOP;g->ride=f;g->timer=32+ri(32);int ox,oz;rot_off(r->rot,0,1,&ox,&oz);for(int k=0;k<4;k++)if(DX[k]==ox&&DZ[k]==oz)g->dir=k;return;}
        if(r->nq<qcap(f)){g->state=G_QUEUE;g->ride=f;g->qpos=qlen(f);g->timer=0;r->q[r->nq++]=gi;return;}
        think(g,TH_QUEUE,f);g->dest=-1;g->happy=MAXI(0,g->happy-.01f);
      }else{for(int j=0,k=ri(4);j<4;j++,k=(k+1)&3){int nx=g->tx+DX[k],nz=g->tz+DZ[k];if(INMAP(nx,nz)&&d[TIDX(nx,nz)]<v){guest_step_to(g,k);return;}}g->dest=-1;}
    }
  }
  // wander: prefer onwards over turning back
  int o[4],n=0;for(int k=0;k<4;k++)if(k!=((g->dir+2)&3)&&walkable(g->tx+DX[k],g->tz+DZ[k])){o[n++]=k;if(k==g->dir)o[n++]=k;if(n>=4)break;}
  if(n)guest_step_to(g,o[ri(n)]);
  else if(walkable(g->tx+DX[(g->dir+2)&3],g->tz+DZ[(g->dir+2)&3]))guest_step_to(g,(g->dir+2)&3);
  else g->timer=24;
}
static void guest_shop(Guest*g){
  Ride*r=&W->ride[g->ride];g->state=G_WALK;g->dest=-1;if(!r->used||r->state!=RS_OPEN)return;
  int p=r->price;if(p>g->cash)return;
  if(p>fair_stall(r->type)*1.65f){think(g,TH_DEAR,(int)(r-W->ride));return;}   // the price went up on the way here
  g->cash-=p;g->spent+=p;if(p){earn(p,L_STALLS);r->income+=p;}
  r->riders++;r->mriders++;float good=1-p/MAXI(fair_stall(r->type),1.0f);g->happy=MINI(1,g->happy+.05f+.05f*good);
  int stock=0;
  switch(r->type){
  case S_SPUDS:g->hunger=0;g->thirst+=.15f;g->bladder+=.12f;g->item=1;g->litter=6+ri(8);stock=90;think(g,TH_TASTY,-1);break;
  case S_FIZZ:g->thirst=0;g->bladder+=.28f;g->item=2;g->litter=6+ri(8);stock=50;break;
  case S_FROST:g->hunger*=.4f;g->thirst*=.5f;g->item=3;g->litter=5+ri(6);g->happy=MINI(1,g->happy+.04f);stock=60;think(g,TH_TASTY,-1);break;
  case S_LOO:g->bladder=0;break;
  case S_AID:g->queasy=0;break;
  case S_BALLOON:g->item=4+ri(12);g->happy=MINI(1,g->happy+.12f);stock=60;break;
  }
  if(stock){pay(stock,L_STOCK);r->income-=stock;}
}
static void guest_rode(int gi,Ride*r,int id){
  Guest*g=&W->g[gi];float m=fabsf(r->force-g->pref),v=fair_value(r);bool first=!((g->rode>>id)&1);
  float joy=.05f+r->thrill*.018f-m*.018f+(first?.03f:0)+(1-r->price/v)*.05f;
  g->happy=clampf(g->happy+joy,0,1);g->queasy=clampf(g->queasy+r->queasy*.035f*(.6f+.8f*rf()),0,1);g->rode|=1ull<<id;g->rides++;g->energy-=.012f;
  if(joy>.17f)think(g,TH_THRILL,id);else if(r->price<v*.55f&&ri(2))think(g,TH_BARGAIN,id);else if(joy>.06f)think(g,TH_FUN,id);
  r->sat+=(clampf(.5f+joy*2.6f,0,1)-r->sat)*.03f;
}
static void guest_board(int gi,Ride*r,int id){
  Guest*g=&W->g[gi];g->state=G_RIDE;g->ride=id;int p=MINI(r->price,g->cash);g->cash-=p;g->spent+=p;earn(p,L_RIDES);r->income+=p;r->riders++;r->mriders++;
}
static void guests_tick(void){
  int stag=W->tick&31;double hs=0;int hn=0;
  for(int i=0;i<W->ng;i++){
    Guest*g=&W->g[i];
    if(i+8<W->ng)__builtin_prefetch(g+8);
    if(!g->used)continue;
    g->px=g->x;g->pz=g->z;
    if((i&31)==stag){ // slow needs, once a second per guest
      g->hunger=MINI(g->hunger+1/260.f,1);g->thirst=MINI(g->thirst+1/210.f,1);g->bladder=MINI(g->bladder+1/900.f,1);g->energy-=g->state==G_SIT?-.03f:1/620.f;g->queasy=MAXI(g->queasy-1/90.f,0);g->ttime++;
      if(g->hunger>.85f)g->happy-=.0022f;
      if(g->thirst>.85f)g->happy-=.0022f;
      if(W->wet>.5f)g->happy-=.0007f;
      if(g->bladder>.85f)g->happy-=.0035f;
      if(g->state==G_QUEUE){g->happy-=.0009f;g->timer++;if(g->timer>150)g->happy-=.002f;
        int q=g->ride;bool shut=!ride_ready(q);if((shut&&g->timer>15&&ri(8)==0)||g->timer>220+(int)(g->seed%100)||g->energy<.03f){think(g,shut&&W->ride[q].state==RS_BROKEN?TH_BROKEN:TH_QUEUE,q);queue_leave(q,i);}}
      g->happy=clampf(g->happy,0,1);
    }
    hs+=g->happy;hn++;
    if(g->state==G_RIDE)continue;
    if(g->state==G_QUEUE){continue;}
    if(g->timer>0){g->timer--;if(g->timer==0&&g->state==G_SHOP)guest_shop(g);if(g->timer==0&&g->state==G_SIT)g->state=G_WALK;continue;}
    float ax=g->dx-g->x,az=g->dz-g->z,l2=ax*ax+az*az,sp=g->speed*TICK*(g->energy<.25f?.75f:1);
    if(l2<=sp*sp){g->x=g->dx;g->z=g->dz;if(g->state==G_LEAVE){guest_gone(g);continue;}guest_arrive(i);}
    else{float q=sp/sqrtf(l2);g->x+=ax*q;g->z+=az*q;}
  }
  while(W->ng&&!W->g[W->ng-1].used)W->ng--;
  if(hn)W->avg_happy=(float)(hs/hn);
}
static void queue_tick(int id){
  Ride*r=&W->ride[id];
  for(int i=0;i<r->nq;i++){
    Guest*g=&W->g[r->q[i]];float want=i*.2f+.05f;
    if(g->qpos>want){g->qpos=MAXI(want,g->qpos-g->speed*TICK*1.1f);
      float x=g->x,z=g->z;qpoint(id,g->qpos,&x,&z);float ax=x-g->x,az=z-g->z,l=sqrtf(ax*ax+az*az),m=.045f;
      if(l>m){ax*=m/l;az*=m/l;}
      if(l>.004f){g->dir=fabsf(ax)>fabsf(az)?(ax>0?1:3):(az>0?0:2);}
      g->x+=ax;g->z+=az;}
  }
}
static int queue_pop(int id){Ride*r=&W->ride[id];if(!r->nq)return -1;int g=r->q[0];if(W->g[g].qpos>.35f)return -1;memmove(r->q,r->q+1,sizeof(s16)*(r->nq-1));r->nq--;return g;}
// Next guest to board. Anyone who finds the price has gone up too far walks away instead.
static int queue_next(int id){
  int g=queue_pop(id);if(g<0)return -1;Ride*r=&W->ride[id];if(r->price<=W->g[g].cash&&r->price<=fair_value(r)*1.6f)return g;
  int x,z;front_of(r,r->ex,r->ez,&x,&z);guest_free_from_ride(g,x,z);think(&W->g[g],TH_DEAR,id);return -1;
}

// ---- ride operation -----------------------------------------------------
static int seg_of(const Track*k,float s){int g=k->nhold-1;for(int i=0;i<k->nhold;i++)if(s>k->hold[i]+.002f)g=i;return g;}
static bool block_free(const Coaster*c,const Track*k,int me,int seg){
  if(k->nhold<2)return true;
  for(int t=0;t<c->trains;t++)if(t!=me){float tail=c->tr[t].s-c->cars*CARLEN;if(tail<0)tail+=k->len;if(seg_of(k,c->tr[t].s)==seg||seg_of(k,tail)==seg)return false;}
  return true;
}
static void coaster_tick(int id){
  Ride*r=&W->ride[id];int co=r->coaster-1;Coaster*c=&W->co[co];Track*k=&TK[co];if(!c->ok||!k->n)return;
  int cap=c->cars*4,xx,xz;front_of(r,r->xx,r->xz,&xx,&xz);
  for(int t=0;t<c->trains;t++){
    Train*q=&c->tr[t];q->ps=q->s;
    if(q->state==TR_UNLOAD){
      if(q->timer>0){q->timer--;continue;}
      for(int i=0;i<q->nr;i++){guest_rode(q->rider[i],r,id);guest_free_from_ride(q->rider[i],xx,xz);}
      q->nr=0;q->state=TR_LOAD;q->timer=0;continue;
    }
    if(q->state==TR_LOAD){
      q->timer=q->nr?q->timer+1:0;   // the wait for more riders starts with the first one aboard
      if(r->state==RS_OPEN&&q->nr<cap&&(q->timer&3)==0&&ride_ready(id)){int g=queue_next(id);if(g>=0){guest_board(g,r,id);q->rider[q->nr++]=g;}}
      bool go=q->nr>=cap||(q->nr>=cap/2&&q->timer>32*8)||(q->nr>0&&q->timer>32*16);
      bool send=false;if(!q->nr&&k->nhold>1)for(int o=0;o<c->trains;o++)if(o!=t&&c->tr[o].state==TR_RUN&&c->tr[o].v==0&&c->tr[o].s==k->hold[k->nhold-1])send=true;
      bool aboard=false;for(int o=0;o<c->trains;o++)if(c->tr[o].state==TR_RUN&&c->tr[o].nr)aboard=true;send=send&&aboard;   // clear the platform for a train waiting outside
      if((send||(go&&r->state==RS_OPEN))&&block_free(c,k,t,0)){q->state=TR_RUN;q->v=.05f;q->s+=.004f;if(q->nr)r->wear+=.4f;}
      continue;
    }
    float kg=0;for(int i=0;i<q->nr;i++)kg+=rider_kg(q->rider[i]);
    for(int sub=0;sub<4;sub++){
      float s=q->s,v=q->v,stop=-1;if(s<=k->hold[0])stop=k->hold[0]-s;
      else for(int h=1;h<k->nhold;h++)if(k->hold[h]>=s){if(k->hold[h]-s<1&&!block_free(c,k,t,h))stop=k->hold[h]-s;break;}
      train_step(k,c->style,c->cars,kg,&s,&v,TICK/4,stop);
      if(v<-.02f){news(-1,r->x,r->z,"A train on %s rolled back. The ride is closed",r->name);sfx(SFX_BAD,.5f);ride_close(id);return;}
      bool held=false;
      for(int h=0;h<k->nhold;h++)if(q->s<=k->hold[h]&&s>k->hold[h]){
        if(h==0&&q->s>=0){q->s=k->hold[0];q->v=0;q->state=TR_UNLOAD;q->timer=32;held=true;break;}
        if(h>0&&!block_free(c,k,t,h)){q->s=k->hold[h];q->v=0;held=true;break;}
      }
      if(held)break;
      if(s>=k->len){s-=k->len;q->ps-=k->len;}
      q->s=s;q->v=v;
    }
    if(q->nr&&(W->tick&15)==0&&track_smp(k,q->s)->dy<-.55f&&q->v>2.5f&&ri(3)==0)sfx(SFX_SCREAM,.5f);
  }
}
static float rider_kg(int g){return 48+(W->g[g].seed>>7)%44;}
static void flat_tick(int id){
  Ride*r=&W->ride[id];const RideType*T=&RT[r->type];Flat*f=&W->fl[id];flat_prev(f);
  if(r->run==0){
    r->timer=r->nr?r->timer+1:0;
    if(r->state==RS_OPEN&&r->nr<T->cap&&(r->timer&3)==0&&ride_ready(id)){int g=queue_next(id);if(g>=0){guest_board(g,r,id);r->rider[r->nr++]=g;}}
    if(r->nr&&r->state==RS_OPEN&&(r->nr>=T->cap||(r->nr>=T->cap/2&&r->timer>32*7)||r->timer>32*14)){
      float seat[MAXRIDERS];for(int i=0;i<r->nr;i++)seat[i]=rider_kg(r->rider[i]);
      flat_begin(r->type,f,seat,r->nr);r->run=1;r->timer=0;r->wear+=.3f;}
    return;
  }
  bool done=false;for(int i=0;i<4&&!done;i++)done=flat_step1(r->type,f);
  if((r->type==R_PLUMMET||r->type==R_COMET||r->type==R_GALLEON)&&(W->tick&15)==0&&f->g<.15f&&ri(3)==0)sfx(SFX_SCREAM,.4f);
  if(done){
    int x,z;front_of(r,r->xx,r->xz,&x,&z);for(int i=0;i<r->nr;i++){guest_rode(r->rider[i],r,id);guest_free_from_ride(r->rider[i],x,z);}
    r->nr=0;r->run=0;r->timer=0;
  }
}

// ---- staff --------------------------------------------------------------
static const int WAGE[3]={24000,36000,30000};static const char*STAFFN[3]={"Sweeper","Mechanic","Entertainer"};
static int staff_hire(int type,int x,int z){
  for(int i=0;i<MAXSTAFF;i++)if(!W->st[i].used){Staff*s=&W->st[i];memset(s,0,sizeof*s);s->used=1;s->type=type;s->tx=x;s->tz=z;s->x=s->px=s->dx=x+.5f;s->z=s->pz=s->dz=z+.5f;s->job=-1;s->seed=rng_next(&W->rng);s->lane=ri(7)-3;return i;}
  return -1;
}
static int nearest_litter(int x,int z){ // short breadth-first look along the paths
  static u16 seen[MAPN*MAPN];static u16 mark_=0;static int qu[1400];static s8 first[MAPN*MAPN];if(++mark_==0){memset(seen,0,sizeof seen);mark_=1;}
  int a=0,b=0;qu[b++]=TIDX(x,z);seen[TIDX(x,z)]=mark_;first[TIDX(x,z)]=-1;
  while(a<b&&b<1390){int c=qu[a++],cx=c%MAPN,cz=c/MAPN;if(c!=TIDX(x,z)&&(W->t[c].litter||W->t[c].mess))return first[c];
    for(int k=0;k<4;k++){int nx=cx+DX[k],nz=cz+DZ[k];if(!walkable(nx,nz))continue;int n=TIDX(nx,nz);if(seen[n]==mark_)continue;seen[n]=mark_;first[n]=c==TIDX(x,z)?k:first[c];qu[b++]=n;}}
  return -1;
}
static void staff_tick(void){
  for(int i=0;i<MAXSTAFF;i++){
    Staff*s=&W->st[i];if(!s->used)continue;
    s->px=s->x;s->pz=s->z;
    if(s->timer>0){if(--s->timer==0){
        if(s->state==1&&INMAP(s->tx,s->tz)){Tile*t=&W->t[TIDX(s->tx,s->tz)];t->litter=t->mess=0;s->done++;}
        if(s->state==2&&s->job>=0){Ride*r=&W->ride[s->job];if(r->used){r->broken=0;if(r->state==RS_BROKEN){r->state=RS_OPEN;news(1,r->x,r->z,"%s is running again",r->name);}r->wear=0;r->reliab=MAXI(40,r->reliab-1);r->mech=-1;}s->job=-1;s->done++;}
        s->state=0;}continue;}
    float ax=s->dx-s->x,az=s->dz-s->z,l=sqrtf(ax*ax+az*az),sp=.8f*TICK*(s->job>=0?1.5f:1);
    if(l>sp){s->x+=ax*sp/l;s->z+=az*sp/l;continue;}
    s->x=s->dx;s->z=s->dz;if(!INMAP(s->tx,s->tz)||!walkable(s->tx,s->tz)){bool ok=false;for(int k=0;k<4;k++)if(walkable(s->tx+DX[k],s->tz+DZ[k])){s->tx+=DX[k];s->tz+=DZ[k];s->dx=s->tx+.5f;s->dz=s->tz+.5f;s->dir=k;ok=true;break;}if(!ok){s->tx=W->gatex;s->tz=W->gatez;s->x=s->px=s->dx=s->tx+.5f;s->z=s->pz=s->dz=s->tz+.5f;s->timer=16;}continue;}
    Tile*t=&W->t[TIDX(s->tx,s->tz)];int go=-1;
    if(s->type==ST_CLEAN){if(t->litter||t->mess){s->state=1;s->timer=26;continue;}go=nearest_litter(s->tx,s->tz);}
    if(s->type==ST_MECH&&s->job>=0){int f=s->job;if(!W->ride[f].used||W->ride[f].state==RS_CLOSED){if(W->ride[f].used)W->ride[f].mech=-1;s->job=-1;}
      else{u16*d=field(f);u16 v=d[TIDX(s->tx,s->tz)];if(v==0){s->state=2;s->timer=32*6;continue;}if(v==0xFFFF){W->ride[f].mech=-1;s->job=-1;}else for(int k=0;k<4;k++){int nx=s->tx+DX[k],nz=s->tz+DZ[k];if(INMAP(nx,nz)&&d[TIDX(nx,nz)]<v){go=k;break;}}}}
    if(s->type==ST_FUN){for(int g=0;g<W->ng;g++){Guest*q=&W->g[g];if(q->used&&fabsf(q->x-s->x)<2.5f&&fabsf(q->z-s->z)<2.5f)q->happy=MINI(1,q->happy+.012f);}if(ri(3)==0){s->timer=40;s->state=3;continue;}}
    if(go<0){int o[4],n=0;for(int k=0;k<4;k++)if(k!=((s->dir+2)&3)&&walkable(s->tx+DX[k],s->tz+DZ[k]))o[n++]=k;go=n?o[ri(n)]:walkable(s->tx+DX[(s->dir+2)&3],s->tz+DZ[(s->dir+2)&3])?(s->dir+2)&3:-1;}
    if(go<0){s->timer=20;continue;}
    s->dir=go;s->tx+=DX[go];s->tz+=DZ[go];float o=s->lane*.08f;s->dx=s->tx+.5f+DZ[go]*o;s->dz=s->tz+.5f-DX[go]*o;
  }
}

// ---- weather ------------------------------------------------------------
static void weather_tick(void){ // once per 8 ticks
  if(--W->wtimer<=0){int o=W->weather;float r=rf();float dry=W->biome==2?.75f:.5f;
    W->weather=o==2?(r<.6f?1:0):o==1?(r<.45f*(1.5f-dry)?2:0):(r<dry?0:1);W->wtimer=(o==0?1:W->weather==2?1:1)*(500+ri(700));
    if(W->weather==2)news(0,-1,-1,"It has started to rain");}
  float ts=W->weather==0?1:W->weather==1?.62f:.28f,tw=W->weather==2?1:0;
  W->sun+=clampf(ts-W->sun,-.012f,.012f);W->wet+=clampf(tw-W->wet,-.004f,.02f);
}
// ---- calendar -----------------------------------------------------------
#define DAYTICKS 128
static const char*MON[12]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
typedef struct {const char*name,*blurb;int biome;s64 cash,loan;int months,guests;float rep;s64 value;} Scn;
static const Scn SCN[4]={
 {"Fernhollow","A gentle green valley with room to learn. Get the first guests through the gate and keep them smiling.",0,2200000,1500000,12,500,.65f,0},
 {"Saltmarsh Key","Sandy islands and shallow water. Land is tight, so build up and over.",1,2400000,2000000,18,800,.68f,0},
 {"Copper Mesa","Dry canyon country. Wild ground makes wild coasters, and shade is worth paying for.",2,2600000,2500000,24,1000,.70f,0},
 {"Open Meadow","No goals, no money worries, every ride unlocked. Just build.",0,100000000,0,0,0,0,0}};
static int next_unlock(void){int b=-1;for(int i=0;i<R_N;i++)if(!(W->unlocked>>i&1)&&(b<0||RT[i].unlock<RT[b].unlock))b=i;return b;}
static float park_worth(void){float s=0;for(int i=0;i<MAXRIDE;i++)if(W->ride[i].used&&W->ride[i].state!=RS_CLOSED&&RT[W->ride[i].type].kind!=RK_STALL)s+=16+W->ride[i].thrill*8;return s;}
static bool autosave_due;
#define GOALHOLD 3
static void month_end(void){
  W->month++;pay(W->loan*8/1000,L_LOAN);
  static const int RC[4]={0,15000,40000,80000};
  int nu=next_unlock();if(nu>=0&&W->rlevel){pay(RC[W->rlevel],L_LOAN);W->research+=W->rlevel*.34f;if(W->research>=1){W->research-=1;W->unlocked|=1<<nu;news(1,-1,-1,"New design ready: %s",RT[nu].name);sfx(SFX_FAN,.6f);}}
  s64 val=0;for(int i=0;i<MAXRIDE;i++)if(W->ride[i].used){val+=W->ride[i].spent*6/10;W->ride[i].lmriders=W->ride[i].mriders;W->ride[i].mriders=0;}
  memmove(&W->led[1],&W->led[0],sizeof W->led[0]*(HIST-1));memset(&W->led[0],0,sizeof W->led[0]);
  #define SH(a,v) do{memmove(&a[1],&a[0],sizeof(float)*(HIST-1));a[0]=(float)(v);}while(0)
  SH(W->hcash,W->cash/100.0);SH(W->hguest,W->guests);SH(W->hrep,W->rep*100);SH(W->hval,(val+W->cash-W->loan)/100.0);
  #undef SH
  const Scn*s=&SCN[W->scenario];
  if(s->months&&W->goal_state==0){ // a good park, not one good day: the goal has to hold at three month ends running
    int run=0;while(run<MINI(GOALHOLD,W->month)&&W->hguest[run]>=s->guests&&W->hrep[run]>=s->rep*100)run++;bool on=run==GOALHOLD;
    if(on){W->goal_state=1;news(1,-1,-1,"Goal met! %s is a success",s->name);sfx(SFX_FAN,1);}
    else if(run&&W->month+GOALHOLD-run<=s->months)news(1,-1,-1,"On target: %d of %d month ends in a row",run,GOALHOLD);}
  if(s->months&&W->goal_state==0&&W->month>=s->months){W->goal_state=2;news(-1,-1,-1,"Time is up at %s. You can keep building",s->name);}
  if(W->cash<0&&!W->sandbox)news(-1,-1,-1,"The park is overdrawn. Borrow, sell or cut costs");
  autosave_due=true;
}
static void day_tick(void){
  W->day++;if(W->day%30==0)month_end();
  {s64 w=0;for(int i=0;i<MAXSTAFF;i++)if(W->st[i].used)w+=WAGE[W->st[i].type]/120;pay(w,L_WAGES);}   // by the day, so letting people go at month end saves nothing
  int broke=0;for(int i=0;i<MAXRIDE;i++){Ride*r=&W->ride[i];if(!r->used)continue;
    if(r->state!=RS_CLOSED){pay(r->upkeep/30,L_UPKEEP);r->income-=r->upkeep/30;}
    if(r->state==RS_OPEN&&RT[r->type].kind!=RK_STALL&&r->run==0&&r->wear>8&&rf()<(r->wear-8)*.0016f*(140-r->reliab)/40){ride_break(i);news(-1,r->x,r->z,"%s has broken down",r->name);sfx(SFX_BAD,.5f);for(int q=0;q<r->nq;q++)think(&W->g[r->q[q]],TH_BROKEN,i);}
    if(r->state==RS_BROKEN){broke++;if(r->mech<0){int b=-1;float bd=1e9f;for(int k=0;k<MAXSTAFF;k++){Staff*s=&W->st[k];if(s->used&&s->type==ST_MECH&&s->job<0&&INMAP(s->tx,s->tz)&&field(i)[TIDX(s->tx,s->tz)]!=0xFFFF){float d=fabsf(s->x-r->x)+fabsf(s->z-r->z);if(d<bd){bd=d;b=k;}}}if(b>=0){W->st[b].job=i;r->mech=b;}else if(W->day%15==0)news(-1,r->x,r->z,"%s needs a mechanic",r->name);}}
    if(r->state==RS_OPEN&&!ride_ready(i)&&W->day%20==0)news(-1,r->x,r->z,"Guests cannot reach %s",r->name);
  }
  int lit=0;for(int i=0;i<MAPN*MAPN;i++)lit+=W->t[i].litter+W->t[i].mess*2;W->stat_litter=lit;
  float target=clampf(W->avg_happy*1.18f-.08f-clampf(lit/(60.0f+W->guests*.6f),0,1)*.22f-broke*.02f,0,1);if(!W->guests)target=.5f;
  W->rep+=(target-W->rep)*.03f;
  if(W->adtimer>0)W->adtimer--;
  if(W->day%10==0){int lost=0;for(int i=0;i<W->ng;i++)if(W->g[i].used&&W->g[i].lost>3)lost++;if(lost>3)news(-1,-1,-1,"%d guests cannot find a path to the gate",lost);
    int c[TH_N]={0};for(int i=0;i<W->ng;i++)if(W->g[i].used&&W->g[i].ttime<40)c[W->g[i].thought]++;int n=MAXI(20,W->guests);
    if(c[TH_LOO]*9>n)news(-1,-1,-1,"Guests are looking for a restroom");
    if(c[TH_HUNGRY]*9>n)news(-1,-1,-1,"Guests are hungry");
    if(c[TH_THIRSTY]*9>n)news(-1,-1,-1,"Guests are thirsty");
    if(c[TH_LITTER]*9>n)news(-1,-1,-1,"Guests are complaining about litter");}
}
static void spawn_tick(void){
  if(field(GATE_F)[TIDX(W->gatex,W->gatez)]!=0)return;
  float worth=park_worth(),fee=W->gatefee/100.0f,want=(worth+12)*(.35f+W->rep*1.05f);
  if(W->adtimer)want*=1.3f;
  want*=1-.3f*W->wet;
  float ok=2+worth*.028f;if(fee>ok)want*=clampf(1-(fee-ok)/(ok+2),.05f,1);
  if(want>MAXGUEST-100)want=MAXGUEST-100;
  float gap=want-W->guests;if(gap<=0)return;
  W->spawnacc+=TICK*clampf(gap*.02f,.12f,14);while(W->spawnacc>=1){W->spawnacc-=1;guest_spawn();}
}
static void sim_tick(void){
  if(path_dirty)paths_update();
  W->tick++;W->rng=W->seed+W->tick*2654435761u;if(!W->rng)W->rng=1;
  for(int i=0;i<8;i++)rng_next(&W->rng);
  ready_update();
  if((W->tick&7)==0){beauty_update();weather_tick();}
  spawn_tick();guests_tick();
  for(int i=0;i<MAXRIDE;i++)if(W->ride[i].used&&RT[W->ride[i].type].kind!=RK_STALL&&W->ride[i].state!=RS_CLOSED){queue_tick(i);if(W->ride[i].coaster)coaster_tick(i);else flat_tick(i);}
  staff_tick();
  if(W->tick%DAYTICKS==0)day_tick();
}

// ---- new world, save, load ----------------------------------------------
static float vnoise(float x,float y,int s){int ix=(int)floorf(x),iy=(int)floorf(y);float fx=smooth01(x-ix),fy=smooth01(y-iy);
  return lerpf(lerpf(hashf(ix+s,iy),hashf(ix+1+s,iy),fx),lerpf(hashf(ix+s,iy+1),hashf(ix+1+s,iy+1),fx),fy);}
static float fbm(float x,float y,int s){return vnoise(x,y,s)*.55f+vnoise(x*2.1f,y*2.1f,s+50)*.3f+vnoise(x*4.3f,y*4.3f,s+90)*.15f;}
static void world_new(int sc){
  if(!W)W=calloc(1,sizeof(World));
  if(!fld)fld=malloc(sizeof(u16)*NF*MAPN*MAPN);
  memset(W,0,sizeof*W);const Scn*s=&SCN[sc];W->magic=0x4C4C4731;W->version=SAVEVER;W->size=sizeof(World);W->scenario=sc;W->n=MAPN;W->seed=7717+sc*977;W->biome=s->biome;W->sandbox=sc==3;
  W->cash=s->cash;W->loan=s->loan;W->loanmax=s->loan*3;W->gatefee=300;W->rep=.5f;W->avg_happy=.6f;W->rlevel=sc==3?0:1;W->day=60;W->water=3;W->sun=1;W->wtimer=2400;
  W->gatex=MAPN/2;W->gatez=0;
  for(int i=0;i<R_N;i++)if(RT[i].unlock==0||sc==3)W->unlocked|=1<<i;
  static float hh[MAPN+1][MAPN+1];
  for(int z=0;z<=MAPN;z++)for(int x=0;x<=MAPN;x++){
    float dx=x-MAPN/2.f,d=sqrtf(dx*dx*1.1f+z*z*.9f)/MAPN,h,n=fbm(x*.045f,z*.045f,sc*200);float gate=smooth01(1.25f-sqrtf(dx*dx+z*z*.6f)/16);
    if(sc==0){h=2.2f+n*7+MAXI(0,d-.45f)*13;float rv=fabsf(x-(MAPN*.74f+sinf(z*.09f)*7));h-=clampf(1-rv/5.5f,0,1)*5.0f;}
    else if(sc==1){h=.4f+n*7.2f;float is=fbm(x*.07f,z*.07f,900);h+=(is-.5f)*5;}
    else if(sc==2){h=3+n*6;float me=fbm(x*.055f+9,z*.055f,400);if(me>.53f)h+=clampf((me-.53f)*60,0,6);if(me<.36f)h-=clampf((.36f-me)*26,0,4);}
    else h=3.4f+n*1.8f;
    hh[z][x]=lerpf(h,4,gate);
  }
  for(int z=0;z<=MAPN;z++)for(int x=0;x<=MAPN;x++)W->vh[z][x]=(s8)clampi((int)lrintf(hh[z][x]),0,20);
  for(int it=0;it<40;it++){bool ch=false;for(int z=0;z<=MAPN;z++)for(int x=0;x<=MAPN;x++)for(int k=0;k<4;k++){int nx=x+DX[k],nz=z+DZ[k];if(nx<0||nz<0||nx>MAPN||nz>MAPN)continue;if(W->vh[z][x]>W->vh[nz][nx]+1){W->vh[z][x]--;ch=true;break;}}if(!ch)break;}
  for(int z=0;z<4;z++)for(int x=W->gatex-3;x<=W->gatex+4;x++)W->vh[z][x]=4;
  for(int it=0;it<20;it++)for(int z=0;z<=MAPN;z++)for(int x=0;x<=MAPN;x++)for(int k=0;k<4;k++){int nx=x+DX[k],nz=z+DZ[k];if(nx<0||nz<0||nx>MAPN||nz>MAPN)continue;bool g=z<4&&x>=W->gatex-3&&x<=W->gatex+4;if(g)continue;if(W->vh[z][x]>W->vh[nz][nx]+1)W->vh[z][x]=W->vh[nz][nx]+1;if(W->vh[z][x]<W->vh[nz][nx]-1)W->vh[z][x]=W->vh[nz][nx]-1;}
  for(int c=0;c<MAXCOAST;c++)TK[c].n=0;
  occ_rebuild();
  W->t[TIDX(W->gatex-1,0)].ride=W->t[TIDX(W->gatex+1,0)].ride=255;W->t[TIDX(W->gatex-1,0)].part=W->t[TIDX(W->gatex+1,0)].part=PART_GATE;
  for(int z=0;z<9;z++)if(!tile_wet(W->gatex,z))W->t[TIDX(W->gatex,z)].kind=K_PATH;
  for(int z=1;z<MAPN-1;z++)for(int x=1;x<MAPN-1;x++){Tile*t=&W->t[TIDX(x,z)];if(t->kind||t->ride||tile_wet(x,z)||(abs(x-W->gatex)<3&&z<11))continue;
    float f=fbm(x*.09f,z*.09f,sc*77+300),r=hashf(x*7+1,z*13+sc);float dens=clampf((f-.46f)*2.6f,0,.65f)+(sc==3?-.1f:.012f);if(r<dens){t->var=(u8)hash2(x,z);float q=hashf(x+400,z);
      t->scen=sc==1?(q<.75f?SC_PALM:SC_SHRUB):sc==2?(q<.45f?SC_CACTUS:q<.75f?SC_ROCK:SC_SHRUB):(q<.42f?SC_OAK:q<.72f?SC_PINE:q<.84f?SC_BIRCH:SC_SHRUB);}}
  memset(fver,0,sizeof fver);memset(W->beauty,0,sizeof W->beauty);W->rng=W->seed|1;mark_all();paths_update();
  for(int i=0;i<12;i++)beauty_update();
  news(1,-1,-1,"Welcome to %s",s->name);
}
static u32 checksum(const u8*p,size_t n){u32 h=2166136261u;for(size_t i=0;i<n;i++){h^=p[i];h*=16777619u;}return h;}
static bool world_save(const char*name){
  char p[600];snprintf(p,sizeof p,"%s%s.park",plat_save_dir(),name);size_t n=sizeof(World)+4;u8*b=malloc(n);memcpy(b,W,sizeof(World));u32 c=checksum(b,sizeof(World));memcpy(b+sizeof(World),&c,4);
  bool ok=plat_atomic_write(p,b,n);free(b);return ok;
}
static void world_relink(void){
  occ_rebuild();for(int i=0;i<MAXCOAST;i++){TK[i].n=0;if(W->co[i].used){track_build(&TK[i],W->co[i].p,W->co[i].np,W->co[i].closed);if(W->co[i].ok)track_vet(&TK[i],W->co[i].style,W->co[i].cars);}}
  memset(fver,0,sizeof fver);mark_all();paths_update();
}
// A save is only trusted after every number used as an index or a size has been checked.
static bool world_valid(const World*w){
  #define RNG_(v,a,b) if(!((v)>=(a)&&(v)<=(b)))return false
  #define FIN(v) if(!isfinite(v)||fabsf(v)>1e7f)return false
  RNG_(w->scenario,0,3);RNG_(w->biome,0,2);RNG_(w->n,MAPN,MAPN);RNG_(w->ng,0,MAXGUEST);RNG_(w->gatex,2,MAPN-3);RNG_(w->gatez,0,MAPN-1);RNG_(w->bat,0,MAPN-8);if(w->bat%8)return false;RNG_(w->rlevel,0,3);RNG_(w->nnews,0,NNEWS);RNG_(w->guests,0,MAXGUEST);RNG_(w->weather,0,2);RNG_(w->tick,0,2000000000);RNG_(w->day,0,100000000);RNG_(w->month,0,10000000);
  FIN(w->rep);FIN(w->research);FIN(w->avg_happy);FIN(w->wet);FIN(w->sun);FIN(w->spawnacc);
  for(int i=0;i<NNEWS;i++)if(!memchr(w->news[i].s,0,sizeof w->news[i].s))return false;
  for(int z=0;z<=MAPN;z++)for(int x=0;x<=MAPN;x++)RNG_(w->vh[z][x],0,40);
  for(int i=0;i<MAPN*MAPN;i++){const Tile*t=&w->t[i];RNG_(t->kind,0,K_QUEUE);RNG_(t->scen,0,SC_N-1);RNG_(t->furn,0,F_N-1);RNG_(t->part,0,PART_GATE);if(t->ride&&t->ride!=255){RNG_(t->ride,1,MAXRIDE);if(!w->ride[t->ride-1].used)return false;}FIN(w->beauty[i]);}
  int seen=0;
  for(int i=0;i<MAXRIDE;i++){const Ride*r=&w->ride[i];if(!r->used)continue;
    RNG_(r->type,0,R_N-1);RNG_(r->rot,0,3);RNG_(r->state,0,RS_BROKEN);RNG_(r->x,0,MAPN-1);RNG_(r->z,0,MAPN-1);RNG_(r->ex,0,MAPN-1);RNG_(r->ez,0,MAPN-1);RNG_(r->xx,0,MAPN-1);RNG_(r->xz,0,MAPN-1);RNG_(r->nq,0,QUEMAX);RNG_(r->nr,0,MAXRIDERS);RNG_(r->mech,-1,MAXSTAFF-1);RNG_(r->price,0,100000);for(int k=0;k<3;k++)RNG_(r->col[k],0,11);FIN(r->value);
    if(!memchr(r->name,0,sizeof r->name))return false;
    for(int k=0;k<r->nq;k++){RNG_(r->q[k],0,w->ng-1);if(!w->g[r->q[k]].used)return false;}
    for(int k=0;k<r->nr;k++){RNG_(r->rider[k],0,w->ng-1);if(!w->g[r->rider[k]].used)return false;}
    FIN(r->thrill);FIN(r->force);FIN(r->queasy);FIN(r->wear);FIN(r->sat);
    if((RT[r->type].kind==RK_COASTER)!=(r->coaster!=0))return false;
    if(r->coaster){RNG_(r->coaster,1,MAXCOAST);if(!w->co[r->coaster-1].used||(seen>>(r->coaster-1)&1))return false;seen|=1<<(r->coaster-1);}}
  for(int i=0;i<MAXRIDE;i++){const float*f=&w->fl[i].a;for(int k=0;k<15;k++)FIN(f[k]);for(int k=0;k<24;k++){FIN(w->fl[i].load[k]);const Body*b=&w->fl[i].o[k];FIN(b->x);FIN(b->z);FIN(b->a);FIN(b->vx);FIN(b->vz);FIN(b->w);FIN(b->px);FIN(b->pz);FIN(b->pa);RNG_(b->tgt,0,9);}RNG_(w->fl[i].n,0,24);RNG_(w->fl[i].ph,0,2);}
  for(int i=0;i<MAXCOAST;i++){const Coaster*c=&w->co[i];if(!c->used)continue;if(!(seen>>i&1))return false;
    RNG_(c->style,0,2);RNG_(c->cars,1,5);RNG_(c->trains,1,MAXTRAIN);RNG_(c->np,1,MAXPIECE);
    for(int k=0;k<c->np;k++){const Piece*p=&c->p[k];RNG_(p->type,0,P_BOOST);RNG_(p->rad,0,3);RNG_(p->dir,0,3);RNG_(p->s0,-2,2);RNG_(p->s1,-2,2);RNG_(p->side,-1,1);RNG_(p->hx,0,2*MAPN);RNG_(p->hz,0,2*MAPN);RNG_(p->hy,0,200);if(p->type==P_TURN&&!p->side)return false;}
    for(int t=0;t<MAXTRAIN;t++){const Train*q=&c->tr[t];FIN(q->s);FIN(q->ps);FIN(q->v);RNG_(q->state,0,TR_UNLOAD);RNG_(q->nr,0,c->cars*4);RNG_(q->s,-50,20000);for(int k=0;k<q->nr;k++){RNG_(q->rider[k],0,w->ng-1);if(!w->g[q->rider[k]].used)return false;}}}
  int used=0;
  for(int i=0;i<MAXGUEST;i++){const Guest*g=&w->g[i];if(!g->used)continue;used++;if(i>=w->ng)return false;
    RNG_(g->x,-2,MAPN);RNG_(g->z,-2,MAPN);RNG_(g->dx,-2,MAPN);RNG_(g->dz,-2,MAPN);RNG_(g->px,-2,MAPN);RNG_(g->pz,-2,MAPN);RNG_(g->tx,0,MAPN-1);RNG_(g->tz,0,MAPN-1);RNG_(g->dest,-1,MAXRIDE);RNG_(g->state,0,G_LEAVE);RNG_(g->dir,0,3);RNG_(g->ride,-1,MAXRIDE-1);RNG_(g->tride,-1,MAXRIDE-1);RNG_(g->thought,0,TH_N-1);
    if((g->state==G_QUEUE||g->state==G_RIDE||g->state==G_SHOP)&&(g->ride<0||!w->ride[g->ride].used))return false;
    if(g->tride>=0&&!w->ride[g->tride].used)return false;
    RNG_(g->shirt,0,11);RNG_(g->pants,0,4);RNG_(g->skin,0,5);RNG_(g->hair,0,5);RNG_(g->item,0,15);FIN(g->happy);FIN(g->hunger);FIN(g->thirst);FIN(g->bladder);FIN(g->energy);FIN(g->queasy);FIN(g->speed);FIN(g->qpos);FIN(g->pref);}
  if(used!=w->guests)return false;
  for(int i=0;i<MAXSTAFF;i++){const Staff*s=&w->st[i];if(!s->used)continue;RNG_(s->type,0,ST_FUN);RNG_(s->job,-1,MAXRIDE-1);RNG_(s->tx,-1,MAPN);RNG_(s->tz,-1,MAPN);RNG_(s->x,-2,MAPN+1);RNG_(s->z,-2,MAPN+1);RNG_(s->dx,-2,MAPN+1);RNG_(s->dz,-2,MAPN+1);RNG_(s->dir,0,3);}
  return true;
  #undef RNG_
  #undef FIN
}
static bool load_file(const char*path){
  FILE*f=fopen(path,"rb");if(!f)return false;
  World*w=malloc(sizeof(World));u32 c=0;bool ok=fread(w,1,sizeof(World),f)==sizeof(World)&&fread(&c,1,4,f)==4;fclose(f);
  ok=ok&&w->magic==0x4C4C4731&&w->version==SAVEVER&&w->size==sizeof(World)&&checksum((u8*)w,sizeof(World))==c&&world_valid(w);
  if(ok){if(!W)W=calloc(1,sizeof(World));if(!fld)fld=malloc(sizeof(u16)*NF*MAPN*MAPN);memcpy(W,w,sizeof(World));world_relink();}
  free(w);return ok;
}
// Falls back to the copy kept from the save before, if the newest file is damaged.
static bool world_load(const char*name){
  char p[600];snprintf(p,sizeof p,"%s%s.park",plat_save_dir(),name);if(load_file(p))return true;
  char q[610];snprintf(q,sizeof q,"%s.bak",p);return load_file(q);
}
static bool save_exists(const char*name){for(int i=0;i<2;i++){char p[610];snprintf(p,sizeof p,"%s%s.park%s",plat_save_dir(),name,i?".bak":"");FILE*f=fopen(p,"rb");if(f){fclose(f);return true;}}return false;}   // the older copy counts: world_load falls back to it
