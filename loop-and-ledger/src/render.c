// CPU renderer. The screen is split into 64x64 tiles; worker threads fill them
// independently. The unmoving world is kept as cached 2x2 supersampled colour + depth
// tiles in a wrap-around grid tied to the world, not the screen. So a still camera draws
// only what moves, and a panning camera adds only the strip of tiles that comes into view.
#include "base.h"
#include <immintrin.h>

// ---- worker pool --------------------------------------------------------
int g_workers=1;
static pthread_t pool_th[MAX_WORKERS];
static pthread_mutex_t pool_mx=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t pool_go=PTHREAD_COND_INITIALIZER,pool_done=PTHREAD_COND_INITIALIZER;
static JobFn pool_fn; static void*pool_ctx; static int pool_items; static volatile int pool_next;
static int pool_active; static u32 pool_gen;
static void pool_work(int w){
  for(;;){int i=__atomic_fetch_add(&pool_next,1,__ATOMIC_RELAXED);if(i>=pool_items)break;pool_fn(pool_ctx,i,w);}
}
static void*pool_main(void*arg){
  int w=(int)(intptr_t)arg;u32 seen=0;
  for(;;){
    pthread_mutex_lock(&pool_mx);
    while(pool_gen==seen)pthread_cond_wait(&pool_go,&pool_mx);
    seen=pool_gen;pthread_mutex_unlock(&pool_mx);
    pool_work(w);
    pthread_mutex_lock(&pool_mx);
    if(--pool_active==0)pthread_cond_signal(&pool_done);
    pthread_mutex_unlock(&pool_mx);
  }
  return 0;
}
void jobs_init(int n){
  g_workers=clampi(n,1,MAX_WORKERS);
  for(int i=1;i<g_workers;i++)pthread_create(&pool_th[i],0,pool_main,(void*)(intptr_t)i);
}
void jobs_run(JobFn fn,void*ctx,int items){
  if(items<=0)return;
  if(g_workers==1||items==1){for(int i=0;i<items;i++)fn(ctx,i,0);return;}
  pthread_mutex_lock(&pool_mx);
  pool_fn=fn;pool_ctx=ctx;pool_items=items;pool_next=0;pool_active=g_workers-1;pool_gen++;
  pthread_cond_broadcast(&pool_go);pthread_mutex_unlock(&pool_mx);
  pool_work(0);
  pthread_mutex_lock(&pool_mx);
  while(pool_active)pthread_cond_wait(&pool_done,&pool_mx);
  pthread_mutex_unlock(&pool_mx);
}

// ---- camera -------------------------------------------------------------
// Orthographic. ox, oy: top-left of the screen on the endless drawing plane, always whole pixels.
typedef struct {V3 c;float yaw,pitch,scale;int w,h;V3 R,U,D;float ox,oy;} Cam;
static void cam_origin(Cam*k){k->ox=floorf(k->scale*vdot(k->c,k->R)-k->w*.5f+.5f);k->oy=floorf(-k->scale*vdot(k->c,k->U)-k->h*.5f+.5f);}
static void cam_update(Cam*k){
  float cy=cosf(k->yaw),sy=sinf(k->yaw),cp=cosf(k->pitch),sp=sinf(k->pitch);
  k->R=v3(cy,0,-sy);k->U=v3(sy*sp,cp,cy*sp);k->D=v3(sy*cp,-sp,cy*cp);cam_origin(k);
}
static inline V3 cam_proj(const Cam*k,V3 p){
  return v3(k->scale*vdot(p,k->R)-k->ox,-k->scale*vdot(p,k->U)-k->oy,vdot(p,k->D));
}
static V3 cam_unproj(const Cam*k,float sx,float sy,float z){
  float a=(sx+k->ox)/k->scale,b=-(sy+k->oy)/k->scale;
  return vadd(vadd(vmul(k->R,a),vmul(k->U,b)),vmul(k->D,z));
}

// ---- lighting -----------------------------------------------------------
static V3 SUN;      // unit vector towards the sun
static float g_sun=1;   // 0..1 share of direct sunlight, lowered by cloud
static void light_init(void){SUN=vnorm(v3(-0.55f,0.86f,-0.38f));}
// Returns lit colour in RGB and, in the top byte, the fraction that is left in shadow.
static inline u32 shade(u32 col,V3 n){
  float d=vdot(n,SUN);if(d<0)d=0;
  float amb=0.50f+0.14f*n.y+0.05f*n.x,dif=0.62f*d,t=amb+dif;
  float r=((col>>16)&255)*(amb*0.90f+dif*1.06f),g=((col>>8)&255)*(amb*0.95f+dif*1.01f),b=(col&255)*(amb*1.10f+dif*0.90f);
  int R=r>255?255:(int)r,G=g>255?255:(int)g,B=b>255?255:(int)b,A=(int)(255*amb/t);
  return ((u32)A<<24)|RGB(R,G,B);
}

// ---- triangles ----------------------------------------------------------
typedef struct {V3 a,b,c;u32 lit;} WTri;               // world space, pre-lit
typedef struct {WTri*t;int n,cap;V3 lo,hi;} Mesh;       // lo, hi: bounding box
static void mesh_add(Mesh*m,V3 a,V3 b,V3 c,u32 lit){
  if(m->n==m->cap){m->cap=m->cap?m->cap*2:256;m->t=realloc(m->t,sizeof(WTri)*m->cap);}
  if(!m->n){m->lo=v3(1e9f,1e9f,1e9f);m->hi=v3(-1e9f,-1e9f,-1e9f);}
  V3 p[3]={a,b,c};for(int i=0;i<3;i++){m->lo=v3(MINI(m->lo.x,p[i].x),MINI(m->lo.y,p[i].y),MINI(m->lo.z,p[i].z));m->hi=v3(MAXI(m->hi.x,p[i].x),MAXI(m->hi.y,p[i].y),MAXI(m->hi.z,p[i].z));}
  WTri*t=&m->t[m->n++];t->a=a;t->b=b;t->c=c;t->lit=lit;
}

typedef struct {float x[3],y[3],za,zx,zy;u32 col;u32 flags;} STri; // screen space
enum{TF_BLEND=1};      // darken/tint what is behind, no depth write

#define TILE 64
#define SS 2
#define TS (TILE*SS)
#define BLK 60
typedef struct {int next,n;int id[BLK];} BinBlk;
typedef struct {STri*t;int n,cap;BinBlk*b;int bn,bcap;int*head,*tail;u16*mask;const u8*need;int tiles;} TriBuf;  // mask: which 16x16 px blocks of a tile are touched

typedef struct {
  int w,h,tw,th;                       // output size; tile grid, one wider than the screen each way
  int vx,vy,offx,offy;                 // grid's top-left tile on the drawing plane; screen's offset inside the grid
  int*kx,*ky;u32*kg,gen;u8*need;int nneed; // which plane tile each cache slot holds, and from which world version
  u32*out;                             // final image, w*h
  u32*c2;float*z2;                     // cached static layer, tile-major, supersampled
  u32*c1;                              // cached static layer, resolved, tile-major
  TriBuf st[MAX_WORKERS],dy[MAX_WORKERS];
  u32 bg0,bg1;float bgy0,bgy1;
} View;

static void tribuf_reset(TriBuf*b,int tiles){
  if(b->tiles<tiles){b->head=realloc(b->head,sizeof(int)*tiles);b->tail=realloc(b->tail,sizeof(int)*tiles);b->mask=realloc(b->mask,2*tiles);b->tiles=tiles;}
  b->n=0;b->bn=0;b->need=0;memset(b->head,-1,sizeof(int)*tiles);memset(b->mask,0,2*tiles);
}
static void*big_alloc(size_t n){
#ifdef _WIN32
  return _aligned_malloc(n,64);
#else
  void*p=0;if(posix_memalign(&p,64,n))return 0;return p;
#endif
}
static void big_free(void*p){
#ifdef _WIN32
  _aligned_free(p);
#else
  free(p);
#endif
}
static void view_resize(View*v,int w,int h){
  if(v->w==w&&v->h==h)return;
  big_free(v->out);big_free(v->c2);big_free(v->z2);big_free(v->c1);
  v->w=w;v->h=h;v->tw=(w+TILE-1)/TILE+1;v->th=(h+TILE-1)/TILE+1;
  int n=v->tw*v->th;v->kx=realloc(v->kx,4*n);v->ky=realloc(v->ky,4*n);v->kg=realloc(v->kg,4*n);memset(v->kg,0,4*n);v->need=realloc(v->need,n);v->gen++;
  v->out=big_alloc((size_t)w*h*4);v->c2=big_alloc((size_t)n*TS*TS*4);v->z2=big_alloc((size_t)n*TS*TS*4);v->c1=big_alloc((size_t)n*TILE*TILE*4);
}

static inline void push_bin(TriBuf*b,int tile,int id){
  int k=b->head[tile]<0?-1:b->tail[tile];
  if(k<0||b->b[k].n==BLK){
    if(b->bn==b->bcap){b->bcap=b->bcap?b->bcap*2:1024;b->b=realloc(b->b,sizeof(BinBlk)*b->bcap);}
    int j=b->bn++;b->b[j].next=-1;b->b[j].n=0;
    if(k<0)b->head[tile]=j;else b->b[k].next=j;
    b->tail[tile]=j;k=j;
  }
  b->b[k].id[b->b[k].n++]=id;
}
// Add a screen-space triangle (coordinates in supersampled pixels) to its tiles.
static void push_tri(const View*v,TriBuf*b,V3 p0,V3 p1,V3 p2,u32 col,u32 flags,bool cull){
  float ar=(p1.x-p0.x)*(p2.y-p0.y)-(p2.x-p0.x)*(p1.y-p0.y);
  if(cull&&ar<=0)return;
  if(ar==0)return;
  float x0=fminf(p0.x,fminf(p1.x,p2.x)),x1=fmaxf(p0.x,fmaxf(p1.x,p2.x));
  float y0=fminf(p0.y,fminf(p1.y,p2.y)),y1=fmaxf(p0.y,fmaxf(p1.y,p2.y));
  if(x1<0||y1<0||x0>=v->tw*TS||y0>=v->th*TS)return;
  if(ceilf(y0-.5f)>=ceilf(y1-.5f)||ceilf(x0-.5f)>ceilf(x1-.5f))return;
  if(b->n==b->cap){b->cap=b->cap?b->cap*2:4096;b->t=realloc(b->t,sizeof(STri)*b->cap);}
  int id=b->n++;STri*t=&b->t[id];
  t->x[0]=p0.x;t->x[1]=p1.x;t->x[2]=p2.x;t->y[0]=p0.y;t->y[1]=p1.y;t->y[2]=p2.y;
  float inv=1/ar;
  t->zx=((p1.z-p0.z)*(p2.y-p0.y)-(p2.z-p0.z)*(p1.y-p0.y))*inv;
  t->zy=((p2.z-p0.z)*(p1.x-p0.x)-(p1.z-p0.z)*(p2.x-p0.x))*inv;
  t->za=p0.z-t->zx*p0.x-t->zy*p0.y;t->col=col;t->flags=flags;
  int tx0=clampi((int)x0/TS,0,v->tw-1),tx1=clampi((int)x1/TS,0,v->tw-1);
  int ty0=clampi((int)y0/TS,0,v->th-1),ty1=clampi((int)y1/TS,0,v->th-1);
  for(int ty=ty0;ty<=ty1;ty++)for(int tx=tx0;tx<=tx1;tx++){
    int tl=ty*v->tw+tx;if(b->need&&!b->need[tl])continue;push_bin(b,tl,id);
    int ax=clampi(((int)x0-tx*TS)>>5,0,3),bx=clampi(((int)x1-tx*TS)>>5,0,3),ay=clampi(((int)y0-ty*TS)>>5,0,3),by=clampi(((int)y1-ty*TS)>>5,0,3);
    u32 row=((2u<<bx)-1)&~((1u<<ax)-1);for(int y=ay;y<=by;y++)b->mask[tl]|=(u16)(row<<(4*y));}
}

// Fill one scanline span. Written branch-free so the compiler vectorises it.
static inline void span(u32*restrict c,float*restrict z,int n,float z0,float dz,u32 col){
  for(int i=0;i<n;i++){
    float q=z0+dz*(float)i,o=z[i];u32 oc=c[i];
    int m=-(q<o);
    z[i]=q<o?q:o;c[i]=(col&(u32)m)|(oc&~(u32)m);
  }
}
static inline void span_blend(u32*restrict c,const float*restrict z,int n,float z0,float dz,u32 col){
  u32 a=col>>24,ia=256-a;u32 sr=((col>>16)&255)*a,sg=((col>>8)&255)*a,sb=(col&255)*a;
  for(int i=0;i<n;i++){
    float q=z0+dz*(float)i;u32 o=c[i];
    u32 m=-(u32)(q<z[i]);
    u32 r=(((o>>16)&255)*ia+sr)>>8,g=(((o>>8)&255)*ia+sg)>>8,b=((o&255)*ia+sb)>>8;
    u32 k=(o&0xFF000000u)|(r<<16)|(g<<8)|b;
    c[i]=(k&m)|(o&~m);
  }
}
static void raster(const STri*t,u32*c,float*z,int ox,int oy,int W,int H,int stride){
  // sort by y so a shared edge always gives identical x values: no cracks
  int a=0,b=1,d=2,s;
  if(t->y[a]>t->y[b]){s=a;a=b;b=s;}
  if(t->y[b]>t->y[d]){s=b;b=d;d=s;}
  if(t->y[a]>t->y[b]){s=a;a=b;b=s;}
  float ya=t->y[a],yb=t->y[b],yd=t->y[d],xa=t->x[a],xb=t->x[b],xd=t->x[d];
  int y0=MAXI((int)ceilf(ya-.5f),oy),y1=MINI((int)ceilf(yd-.5f),oy+H);
  if(y0>=y1)return;
  float kl=(xd-xa)/(yd-ya),k1=yb>ya?(xb-xa)/(yb-ya):0,k2=yd>yb?(xd-xb)/(yd-yb):0;
  float mx=xa+(yb-ya)*kl;bool midright=xb>mx;
  for(int y=y0;y<y1;y++){
    float fy=y+.5f,xl=xa+(fy-ya)*kl,xs=fy<yb?xa+(fy-ya)*k1:xb+(fy-yb)*k2;
    float l=midright?xl:xs,r=midright?xs:xl;
    int i0=(int)ceilf(l-.5f),i1=(int)ceilf(r-.5f);
    if(i0<ox)i0=ox;
    if(i1>ox+W)i1=ox+W;
    if(i0>=i1)continue;
    int off=(y-oy)*stride+i0-ox;
    float z0=t->za+t->zx*(i0+.5f)+t->zy*fy;
    if(t->flags&TF_BLEND)span_blend(c+off,z+off,i1-i0,z0,t->zx,t->col);
    else span(c+off,z+off,i1-i0,z0,t->zx,t->col);
  }
}
static void raster_bin(const TriBuf*b,int tile,u32*c,float*z,int ox,int oy){
  for(int k=b->head[tile];k>=0;k=b->b[k].next){const BinBlk*q=&b->b[k];for(int i=0;i<q->n;i++)raster(&b->t[q->id[i]],c,z,ox,oy,TS,TS,TS);}
}
// Average 2x2 samples into one pixel.
static void resolve(const u32*restrict s,u32*restrict d,int dstride,int w,int h){
  for(int y=0;y<h;y++){
    const u32*restrict a=s+y*2*TS,*restrict b=a+TS;u32*restrict o=d+y*dstride;
    for(int x=0;x<w;x++){
      u32 p=a[2*x],q=a[2*x+1],r=b[2*x],t=b[2*x+1];
      u32 rb=(p&0xFF00FF)+(q&0xFF00FF)+(r&0xFF00FF)+(t&0xFF00FF)+0x20002;
      u32 g=(p&0xFF00)+(q&0xFF00)+(r&0xFF00)+(t&0xFF00)+0x200;
      o[x]=((rb>>2)&0xFF00FF)|((g>>2)&0xFF00);
    }
  }
}

// ---- sun shadow map -----------------------------------------------------
#define SHD 4096
static float*shd;static Cam shcam;
static void shadow_setup(float half,float top){
  if(!shd)shd=big_alloc((size_t)SHD*SHD*4);
  shcam.D=vmul(SUN,-1);shcam.R=vnorm(vcross(v3(0,1,0),shcam.D));shcam.U=vcross(shcam.D,shcam.R);
  shcam.c=v3(half,top*.25f,half);shcam.w=shcam.h=SHD;shcam.scale=SHD/(half*2*1.52f);cam_origin(&shcam);
}
// The map is split into cells; after an edit only the cells that can see the change are redrawn.
#define SCELL 256
#define SCN_ (SHD/SCELL)
static u8 shd_dirty[SCN_*SCN_];static int sh_list[SCN_*SCN_],nsh;static const Mesh**sh_m;static int sh_n;
static bool shadow_rect(V3 lo,V3 hi,int*x0,int*y0,int*x1,int*y1){
  float ax=1e9f,ay=1e9f,bx=-1e9f,by=-1e9f;for(int i=0;i<8;i++){V3 p=cam_proj(&shcam,v3(i&1?hi.x:lo.x,i&2?hi.y:lo.y,i&4?hi.z:lo.z));ax=MINI(ax,p.x);bx=MAXI(bx,p.x);ay=MINI(ay,p.y);by=MAXI(by,p.y);}
  if(bx<0||by<0||ax>=SHD||ay>=SHD)return false;
  *x0=clampi((int)ax/SCELL,0,SCN_-1);*x1=clampi((int)bx/SCELL,0,SCN_-1);*y0=clampi((int)ay/SCELL,0,SCN_-1);*y1=clampi((int)by/SCELL,0,SCN_-1);return true;
}
static void shadow_invalidate(V3 lo,V3 hi){int x0,y0,x1,y1;if(!shadow_rect(lo,hi,&x0,&y0,&x1,&y1))return;for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++)shd_dirty[y*SCN_+x]=1;}
static void shadow_cell(void*ctx,int item,int w){
  (void)ctx;(void)w;int cx=sh_list[item]%SCN_,cy=sh_list[item]/SCN_,ox=cx*SCELL,oy=cy*SCELL;
  for(int y=oy;y<oy+SCELL;y++){float*r=shd+(size_t)y*SHD+ox;for(int x=0;x<SCELL;x++)r[x]=1e9f;}
  for(int mi=0;mi<sh_n;mi++){const Mesh*m=sh_m[mi];int X0,Y0,X1,Y1;if(!m->n||!shadow_rect(m->lo,m->hi,&X0,&Y0,&X1,&Y1)||cx<X0||cx>X1||cy<Y0||cy>Y1)continue;
   for(int k=0;k<m->n;k++){V3 p[3]={cam_proj(&shcam,m->t[k].a),cam_proj(&shcam,m->t[k].b),cam_proj(&shcam,m->t[k].c)};
    if(MAXI(p[0].x,MAXI(p[1].x,p[2].x))<ox||MINI(p[0].x,MINI(p[1].x,p[2].x))>ox+SCELL)continue;
    int a=0,b=1,c=2,s;if(p[a].y>p[b].y){s=a;a=b;b=s;}if(p[b].y>p[c].y){s=b;b=c;c=s;}if(p[a].y>p[b].y){s=a;a=b;b=s;}
    float ya=p[a].y,yb=p[b].y,yc=p[c].y;
    int y0=MAXI((int)ceilf(ya-.5f),oy),y1=MINI((int)ceilf(yc-.5f),oy+SCELL);if(y0>=y1)continue;
    float ar=(p[1].x-p[0].x)*(p[2].y-p[0].y)-(p[2].x-p[0].x)*(p[1].y-p[0].y);if(fabsf(ar)<1e-6f)continue;
    float zx=((p[1].z-p[0].z)*(p[2].y-p[0].y)-(p[2].z-p[0].z)*(p[1].y-p[0].y))/ar;
    float zy=((p[2].z-p[0].z)*(p[1].x-p[0].x)-(p[1].z-p[0].z)*(p[2].x-p[0].x))/ar;
    float za=p[0].z-zx*p[0].x-zy*p[0].y;
    float kl=(p[c].x-p[a].x)/(yc-ya),k1=yb>ya?(p[b].x-p[a].x)/(yb-ya):0,k2=yc>yb?(p[c].x-p[b].x)/(yc-yb):0;
    bool mr=p[b].x>p[a].x+(yb-ya)*kl;
    for(int y=y0;y<y1;y++){
      float fy=y+.5f,xl=p[a].x+(fy-ya)*kl,xs=fy<yb?p[a].x+(fy-ya)*k1:p[b].x+(fy-yb)*k2;
      int i0=MAXI((int)ceilf((mr?xl:xs)-.5f),ox),i1=MINI((int)ceilf((mr?xs:xl)-.5f),ox+SCELL);
      float*r=shd+(size_t)y*SHD;float q=za+zy*fy;
      for(int x=i0;x<i1;x++){float v=q+zx*(x+.5f);r[x]=v<r[x]?v:r[x];}
    }
   }
  }
}
static void shadow_build(const Mesh**m,int n){
  nsh=0;for(int i=0;i<SCN_*SCN_;i++)if(shd_dirty[i]){sh_list[nsh++]=i;shd_dirty[i]=0;}
  sh_m=m;sh_n=n;jobs_run(shadow_cell,0,nsh);
}
// 1 = sunlit, 0 = shadow
static float shadow_at(V3 p){
  V3 q=cam_proj(&shcam,p);int x=(int)q.x,y=(int)q.y;
  if((unsigned)x>=SHD||(unsigned)y>=SHD)return 1;
  return shd[(size_t)y*SHD+x]<q.z-0.09f?0:1;
}

// ---- static layer -------------------------------------------------------
static inline int fdiv(int a,int b){return a>=0?a/b:-((b-1-a)/b);}
static inline int fmodi(int a,int b){int m=a%b;return m<0?m+b:m;}
static inline int slot_of(const View*v,int tile){return fmodi(v->vy+tile/v->tw,v->th)*v->tw+fmodi(v->vx+tile%v->tw,v->tw);}
// Camera that draws into the tile grid (supersampled) instead of onto the screen.
static Cam grid_cam(const View*v,const Cam*k){Cam g=*k;g.scale*=SS;g.w*=SS;g.h*=SS;g.ox=(float)(v->vx*TS);g.oy=(float)(v->vy*TS);return g;}
static void view_frame(View*v,const Cam*k){int x=(int)k->ox,y=(int)k->oy;v->vx=fdiv(x,TILE);v->vy=fdiv(y,TILE);v->offx=x-v->vx*TILE;v->offy=y-v->vy*TILE;}
typedef struct {View*v;Cam cam;int*list;} StCtx;
static void static_tile(void*ctx,int item,int w){
  (void)w;StCtx*q=ctx;View*v=q->v;const Cam*k=&q->cam;int tile=q->list[item],slot=slot_of(v,tile);
  int tx=tile%v->tw,ty=tile/v->tw;u32*c=v->c2+(size_t)slot*TS*TS;float*z=v->z2+(size_t)slot*TS*TS;
  for(int y=0;y<TS;y++){
    u32 bg=0xFF000000u|col_mix(v->bg0,v->bg1,clampf(((v->vy+ty)*TILE+y/(float)SS-v->bgy0)/(v->bgy1-v->bgy0),0,1));
    for(int x=0;x<TS;x++){c[y*TS+x]=bg;z[y*TS+x]=1e8f;}
  }
  for(int i=0;i<g_workers;i++)raster_bin(&v->st[i],tile,c,z,tx*TS,ty*TS);
  // Look every sample up in the shadow map. Orthographic, so the mapping is affine.
  V3 o=cam_proj(&shcam,cam_unproj(k,tx*TS+.5f,ty*TS+.5f,0));
  V3 ox=cam_proj(&shcam,cam_unproj(k,tx*TS+1.5f,ty*TS+.5f,0));
  V3 oy=cam_proj(&shcam,cam_unproj(k,tx*TS+.5f,ty*TS+1.5f,0));
  V3 oz=cam_proj(&shcam,cam_unproj(k,tx*TS+.5f,ty*TS+.5f,1));
  V3 dx=vsub(ox,o),dy=vsub(oy,o),dz=vsub(oz,o);
  static const float jx[4]={-.9f,.5f,-.5f,.9f},jy[4]={-.5f,-.9f,.9f,.5f};
  // Eight samples at a time. Shaded pixels keep only their ambient share (top byte of the
  // colour); under cloud, sunlit pixels lose part of their direct light the same way.
  const __m256i sk=_mm256_set1_epi32((int)(g_sun*256)),i255=_mm256_set1_epi32(255),hiA=_mm256_set1_epi32((int)0xFF000000u),mRB=_mm256_set1_epi32(0xFF00FF),mG=_mm256_set1_epi32(0xFF00),lim=_mm256_set1_epi32(SHD),wid=_mm256_set1_epi32(SHD);
  const __m256 k8=_mm256_setr_ps(0,1,2,3,4,5,6,7);bool cloudy=g_sun<1;
  for(int y=0;y<TS;y++){
    V3 r=vmad(o,dy,(float)y);const float*jX=jx+(y&1)*2,*jY=jy+(y&1)*2;
    __m256 jxv=_mm256_setr_ps(jX[0],jX[1],jX[0],jX[1],jX[0],jX[1],jX[0],jX[1]),jyv=_mm256_setr_ps(jY[0],jY[1],jY[0],jY[1],jY[0],jY[1],jY[0],jY[1]);
    for(int x=0;x<TS;x+=8){
      u32*cp=c+y*TS+x;__m256i p=_mm256_load_si256((const __m256i*)cp),am=_mm256_srli_epi32(p,24);__m256 zz=_mm256_load_ps(z+y*TS+x);
      __m256i skip=_mm256_or_si256(_mm256_cmpeq_epi32(am,i255),_mm256_castps_si256(_mm256_cmp_ps(zz,_mm256_set1_ps(1e7f),_CMP_GT_OQ)));
      if(_mm256_movemask_epi8(skip)==-1)continue;
      __m256 xs=_mm256_add_ps(_mm256_set1_ps((float)x),k8);
      __m256 sx=_mm256_add_ps(_mm256_fmadd_ps(_mm256_set1_ps(dz.x),zz,_mm256_fmadd_ps(_mm256_set1_ps(dx.x),xs,_mm256_set1_ps(r.x))),jxv);
      __m256 sy=_mm256_add_ps(_mm256_fmadd_ps(_mm256_set1_ps(dz.y),zz,_mm256_fmadd_ps(_mm256_set1_ps(dx.y),xs,_mm256_set1_ps(r.y))),jyv);
      __m256 sz=_mm256_fmadd_ps(_mm256_set1_ps(dz.z),zz,_mm256_fmadd_ps(_mm256_set1_ps(dx.z),xs,_mm256_set1_ps(r.z-0.07f)));
      __m256i ix=_mm256_cvttps_epi32(_mm256_floor_ps(sx)),iy=_mm256_cvttps_epi32(_mm256_floor_ps(sy)),m1=_mm256_set1_epi32(-1);
      __m256i in=_mm256_and_si256(_mm256_and_si256(_mm256_cmpgt_epi32(ix,m1),_mm256_cmpgt_epi32(lim,ix)),_mm256_and_si256(_mm256_cmpgt_epi32(iy,m1),_mm256_cmpgt_epi32(lim,iy)));
      in=_mm256_andnot_si256(skip,in);
      __m256 d=_mm256_mask_i32gather_ps(_mm256_set1_ps(1e9f),shd,_mm256_add_epi32(_mm256_mullo_epi32(iy,wid),ix),_mm256_castsi256_ps(in),4);
      __m256i sh=_mm256_castps_si256(_mm256_cmp_ps(d,sz,_CMP_LT_OQ));
      if(!cloudy&&_mm256_testz_si256(sh,sh))continue;
      __m256i lit=_mm256_add_epi32(am,_mm256_srli_epi32(_mm256_mullo_epi32(_mm256_sub_epi32(i255,am),sk),8));
      __m256i a=_mm256_blendv_epi8(lit,am,sh),keep=cloudy?skip:_mm256_or_si256(skip,_mm256_xor_si256(sh,m1));
      __m256i rb=_mm256_and_si256(_mm256_srli_epi32(_mm256_mullo_epi32(_mm256_and_si256(p,mRB),a),8),mRB),gg=_mm256_and_si256(_mm256_srli_epi32(_mm256_mullo_epi32(_mm256_and_si256(p,mG),a),8),mG);
      _mm256_store_si256((__m256i*)cp,_mm256_blendv_epi8(_mm256_or_si256(_mm256_and_si256(p,hiA),_mm256_or_si256(rb,gg)),p,keep));
    }
  }
  resolve(c,v->c1+(size_t)slot*TILE*TILE,TILE,TILE,TILE);
  v->kx[slot]=v->vx+tx;v->ky[slot]=v->vy+ty;v->kg[slot]=v->gen;
}
typedef struct {View*v;Cam cam;const Mesh**m;} StBin;
// Grid tiles covered by a world box; returns false if it is off the grid.
static bool box_tiles(const View*v,const Cam*g,V3 lo,V3 hi,int*x0,int*y0,int*x1,int*y1){
  float ax=1e9f,ay=1e9f,bx=-1e9f,by=-1e9f;for(int i=0;i<8;i++){V3 p=cam_proj(g,v3(i&1?hi.x:lo.x,i&2?hi.y:lo.y,i&4?hi.z:lo.z));ax=MINI(ax,p.x);bx=MAXI(bx,p.x);ay=MINI(ay,p.y);by=MAXI(by,p.y);}
  if(bx<0||by<0||ax>=v->tw*TS||ay>=v->th*TS)return false;
  *x0=clampi((int)ax/TS,0,v->tw-1);*x1=clampi((int)bx/TS,0,v->tw-1);*y0=clampi((int)ay/TS,0,v->th-1);*y1=clampi((int)by/TS,0,v->th-1);return true;
}
static void static_bin(void*ctx,int item,int w){
  StBin*q=ctx;const Mesh*m=q->m[item];View*v=q->v;TriBuf*b=&v->st[w];const Cam k=q->cam;if(!m->n)return;
  int x0,y0,x1,y1;if(!box_tiles(v,&k,m->lo,m->hi,&x0,&y0,&x1,&y1))return;
  bool any=false;for(int y=y0;y<=y1&&!any;y++)for(int x=x0;x<=x1;x++)if(v->need[y*v->tw+x]){any=true;break;}
  if(!any)return;b->need=v->need;
  for(int i=0;i<m->n;i++){const WTri*t=&m->t[i];push_tri(v,b,cam_proj(&k,t->a),cam_proj(&k,t->b),cam_proj(&k,t->c),t->lit,0,true);}
}
// Something inside this world box changed: forget the cached tiles that show it.
static void view_invalidate(View*v,const Cam*cam,V3 lo,V3 hi){
  Cam g=grid_cam(v,cam);float ax=1e9f,ay=1e9f,bx=-1e9f,by=-1e9f;for(int i=0;i<8;i++){V3 p=cam_proj(&g,v3(i&1?hi.x:lo.x,i&2?hi.y:lo.y,i&4?hi.z:lo.z));ax=MINI(ax,p.x);bx=MAXI(bx,p.x);ay=MINI(ay,p.y);by=MAXI(by,p.y);}
  int x0=v->vx+fdiv((int)floorf(ax),TS),x1=v->vx+fdiv((int)ceilf(bx),TS),y0=v->vy+fdiv((int)floorf(ay),TS),y1=v->vy+fdiv((int)ceilf(by),TS);
  for(int i=0;i<v->tw*v->th;i++)if(v->kg[i]==v->gen&&v->kx[i]>=x0&&v->kx[i]<=x1&&v->ky[i]>=y0&&v->ky[i]<=y1)v->kg[i]=0;
}
// Fill in every visible tile that is missing from the cache.
static void view_static(View*v,const Cam*cam,const Mesh**m,int n){
  static int*list,cap;int tiles=v->tw*v->th;if(tiles>cap){cap=tiles;list=realloc(list,4*cap);}v->nneed=0;
  for(int i=0;i<tiles;i++){int s=slot_of(v,i);bool ok=v->kg[s]==v->gen&&v->kx[s]==v->vx+i%v->tw&&v->ky[s]==v->vy+i/v->tw;v->need[i]=!ok;if(!ok)list[v->nneed++]=i;}
  if(!v->nneed)return;
  for(int i=0;i<g_workers;i++)tribuf_reset(&v->st[i],tiles);
  StBin b={v,grid_cam(v,cam),m};jobs_run(static_bin,&b,n);
  StCtx s={v,grid_cam(v,cam),list};jobs_run(static_tile,&s,v->nneed);
}

// ---- moving layer -------------------------------------------------------
static __thread u32 tl_c[TS*TS] __attribute__((aligned(64)));
static __thread float tl_z[TS*TS] __attribute__((aligned(64)));
static void compose_tile(void*ctx,int tile,int w){
  (void)w;View*v=ctx;int tx=tile%v->tw,ty=tile/v->tw,px=tx*TILE-v->offx,py=ty*TILE-v->offy,slot=slot_of(v,tile);
  int x0=MAXI(0,-px),y0=MAXI(0,-py),x1=MINI(TILE,v->w-px),y1=MINI(TILE,v->h-py);if(x0>=x1||y0>=y1)return;
  const u32*s=v->c1+(size_t)slot*TILE*TILE;for(int y=y0;y<y1;y++)memcpy(v->out+(size_t)(py+y)*v->w+px+x0,s+y*TILE+x0,(x1-x0)*4);
  u32 mask=0;for(int i=0;i<g_workers;i++)mask|=v->dy[i].mask[tile];
  if(!mask)return;
  // Bring in and redraw only the 16x16 pixel blocks that something moving touches.
  const int B=TS/4;const u32*c2=v->c2+(size_t)slot*TS*TS;const float*z2=v->z2+(size_t)slot*TS*TS;
  for(int k=0;k<16;k++)if(mask>>k&1){int o=(k>>2)*B*TS+(k&3)*B;for(int y=0;y<B;y++,o+=TS){memcpy(tl_c+o,c2+o,B*4);memcpy(tl_z+o,z2+o,B*4);}}
  for(int i=0;i<g_workers;i++)raster_bin(&v->dy[i],tile,tl_c,tl_z,tx*TS,ty*TS);
  for(int k=0;k<16;k++)if(mask>>k&1){int H=B/SS,bx=(k&3)*H,by=(k>>2)*H,ax=MAXI(bx,x0),ay=MAXI(by,y0),ex=MINI(bx+H,x1),ey=MINI(by+H,y1);
    if(ax<ex&&ay<ey)resolve(tl_c+ay*SS*TS+ax*SS,v->out+(size_t)(py+ay)*v->w+px+ax,v->w,ex-ax,ey-ay);}
}
static void view_begin(View*v){for(int i=0;i<g_workers;i++)tribuf_reset(&v->dy[i],v->tw*v->th);}
static void view_compose(View*v){jobs_run(compose_tile,v,v->tw*v->th);}

// ---- drawing context: same helpers fill a stored mesh or a live frame ---
typedef struct {
  Mesh*mesh;                 // when set, append here
  View*v;TriBuf*buf;Cam cam; // otherwise project straight to the screen
  float dark;                // 1 = in sun, below 1 = standing in shadow
  u32 tint;float tintk;      // for placement ghosts
  M4 m;
} Draw;
static void d_tri(Draw*d,V3 a,V3 b,V3 c,u32 col){
  a=m_pt(&d->m,a);b=m_pt(&d->m,b);c=m_pt(&d->m,c);
  V3 n=vcross(vsub(b,a),vsub(c,a));
  if(d->mesh){if(d->tintk>0)col=col_mix(col,d->tint,d->tintk);mesh_add(d->mesh,a,b,c,shade(col,vnorm(n)));return;}
  if(vdot(n,d->cam.D)>=0)return;
  if(d->tintk>0)col=col_mix(col,d->tint,d->tintk);
  u32 s=shade(col,vnorm(n));
  if(d->dark<1)s=(s&0xFF000000u)|col_mul(s,d->dark);
  push_tri(d->v,d->buf,cam_proj(&d->cam,a),cam_proj(&d->cam,b),cam_proj(&d->cam,c),s|0xFF000000u,0,true);
}
static inline void d_quad(Draw*d,V3 a,V3 b,V3 c,V3 e,u32 col){d_tri(d,a,b,c,col);d_tri(d,a,c,e,col);}
static void d_blend(Draw*d,V3 a,V3 b,V3 c,u32 argb){  // world space, unlit, translucent
  if(d->mesh)return;
  push_tri(d->v,d->buf,cam_proj(&d->cam,a),cam_proj(&d->cam,b),cam_proj(&d->cam,c),argb,TF_BLEND,false);
}
static void d_draw(Draw*d,View*v,int w,const Cam*cam){
  memset(d,0,sizeof *d);d->v=v;d->buf=&v->dy[w];d->cam=grid_cam(v,cam);d->dark=1;d->m=m_id();
}
static void d_mesh(Draw*d,Mesh*m){memset(d,0,sizeof *d);d->mesh=m;d->dark=1;d->m=m_id();}
