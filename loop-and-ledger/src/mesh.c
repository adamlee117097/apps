// Procedural models. Everything is original and built from boxes, cones,
// tubes and blobs, so there are no asset files to load.
#include "world.h"

static void d_box(Draw*d,float x0,float y0,float z0,float x1,float y1,float z1,u32 col){
  V3 p[8]={{x0,y0,z0},{x1,y0,z0},{x1,y1,z0},{x0,y1,z0},{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1}};
  static const u8 F[6][4]={{0,3,2,1},{5,6,7,4},{4,7,3,0},{1,2,6,5},{3,7,6,2},{0,1,5,4}};
  if(d->mesh){for(int i=0;i<6;i++)d_quad(d,p[F[i][0]],p[F[i][1]],p[F[i][2]],p[F[i][3]],col);return;}
  // Live path: cull whole faces first, then project the eight corners once.
  float ax=vdot(d->m.x,d->cam.D),ay=vdot(d->m.y,d->cam.D),az=vdot(d->m.z,d->cam.D);
  V3 q[8];for(int i=0;i<8;i++)q[i]=cam_proj(&d->cam,m_pt(&d->m,p[i]));
  if(d->tintk>0)col=col_mix(col,d->tint,d->tintk);
  for(int i=0;i<6;i++){
    float f=i==0?-az:i==1?az:i==2?-ax:i==3?ax:i==4?ay:-ay;if(f>=0)continue;
    V3 n=i<2?d->m.z:i<4?d->m.x:d->m.y;if(!(i&1)&&i<4)n=vmul(n,-1);if(i==5)n=vmul(n,-1);
    u32 s=shade(col,vnorm(n));if(d->dark<1)s=col_mul(s,d->dark);
    s|=0xFF000000u;
    push_tri(d->v,d->buf,q[F[i][0]],q[F[i][1]],q[F[i][2]],s,0,true);
    push_tri(d->v,d->buf,q[F[i][0]],q[F[i][2]],q[F[i][3]],s,0,true);
  }
}
static void d_cbox(Draw*d,float x,float y,float z,float w,float h,float l,u32 col){d_box(d,x-w/2,y,z-l/2,x+w/2,y+h,z+l/2,col);}
// Tapered tube along y
static void d_cyl(Draw*d,float x,float z,float r0,float r1,float y0,float y1,int n,u32 col){
  float pa=0,ca=1,sa=0;
  for(int i=1;i<=n;i++){
    float a=2*PI*i/n,c=cosf(a),s=sinf(a);
    V3 A=v3(x+ca*r0,y0,z+sa*r0),B=v3(x+c*r0,y0,z+s*r0),C=v3(x+c*r1,y1,z+s*r1),D=v3(x+ca*r1,y1,z+sa*r1);
    if(r1>1e-4f)d_quad(d,A,D,C,B,col);else d_tri(d,A,v3(x,y1,z),B,col);
    if(r1>1e-4f)d_tri(d,v3(x,y1,z),C,D,col);
    ca=c;sa=s;
  }
  (void)pa;
}
static void d_beam(Draw*d,V3 a,V3 b,float w,float h,u32 col){
  V3 z=vsub(b,a);float l=vlen(z);if(l<1e-4f)return;z=vmul(z,1/l);
  V3 up=fabsf(z.y)>.95f?v3(0,0,1):v3(0,1,0),x=vnorm(vcross(up,z)),y=vcross(z,x);
  M4 s=d->m,m={x,y,z,a};d->m=m_mul(s,m);d_box(d,-w/2,-h/2,0,w/2,h/2,l,col);d->m=s;
}
static void d_blob(Draw*d,float x,float y,float z,float r,float ry,u32 col,int seed,int n){
  V3 ring[4][10];int nr=4;
  for(int i=0;i<nr;i++){float la=-1.05f+2.1f*i/(nr-1),c=cosf(la),s=sinf(la);
    for(int k=0;k<n;k++){float a=2*PI*(k+(i&1)*.5f)/n,j=.88f+.24f*hashf(seed*31+k,i*17+seed);ring[i][k]=v3(x+cosf(a)*c*r*j,y+s*ry*j,z+sinf(a)*c*r*j);}}
  V3 bt=v3(x,y-ry,z),tp=v3(x,y+ry,z);
  for(int k=0;k<n;k++){int e=(k+1)%n;
    u32 c0=col_mul(col,.94f+.12f*hashf(seed+k,3));
    d_tri(d,bt,ring[0][k],ring[0][e],c0);d_tri(d,tp,ring[nr-1][e],ring[nr-1][k],c0);
    for(int i=0;i<nr-1;i++){V3 a=ring[i][k],b=ring[i][e],c=ring[i+1][e],f=ring[i+1][k];
      if(i&1){d_tri(d,a,f,c,c0);d_tri(d,a,c,b,c0);}else{d_tri(d,a,f,b,c0);d_tri(d,b,f,c,c0);}}
  }
}
// Striped awning/canopy cone
static void d_canopy(Draw*d,float r,float y0,float y1,int n,u32 a,u32 b){
  for(int i=0;i<n;i++){float p=2*PI*i/n,q=2*PI*(i+1)/n;V3 A=v3(cosf(p)*r,y0,sinf(p)*r),B=v3(cosf(q)*r,y0,sinf(q)*r),T=v3(0,y1,0);u32 c=i&1?a:b;
    d_tri(d,A,T,B,c);V3 A2=v3(A.x,y0-.13f,A.z),B2=v3(B.x,y0-.13f,B.z);d_quad(d,A2,A,B,B2,col_mul(c,.92f));d_quad(d,B,A,A2,B2,col_mul(c,.7f));}
}

// ---- scenery ------------------------------------------------------------
static void mesh_scenery(Draw*d,int kind,int var){
  M4 s=d->m;float j=hashf(var,7),k=hashf(var,11);
  d->m=m_scale(m_ry(d->m,var*.7f),.86f+.3f*j);
  switch(kind){
  case SC_OAK:{u32 g=col_mix(0x4F8F3A,0x79A93F,k);d_cyl(d,0,0,.09f,.06f,0,.6f,6,0x7A5636);d_blob(d,0,.95f,0,.44f,.40f,g,var,7);d_blob(d,.2f,.75f,.12f,.28f,.24f,col_mul(g,.93f),var+3,6);d_blob(d,-.18f,.72f,-.14f,.29f,.24f,col_mul(g,.97f),var+5,6);break;}
  case SC_PINE:{u32 g=col_mix(0x2F6B47,0x3F8052,k);d_cyl(d,0,0,.07f,.05f,0,.35f,6,0x6B4A30);for(int i=0;i<4;i++)d_cyl(d,0,0,.44f-.09f*i,0,.26f+.34f*i,.80f+.36f*i,8,col_mul(g,.9f+.06f*i));break;}
  case SC_BIRCH:{u32 g=col_mix(0xE0A93A,0xC9782F,k);d_cyl(d,0,0,.05f,.035f,0,.85f,5,0xE9E4D8);d_blob(d,0,1.05f,0,.32f,.42f,g,var,7);d_blob(d,.08f,.74f,.05f,.24f,.2f,col_mul(g,.92f),var+2,6);break;}
  case SC_PALM:{V3 a=v3(0,0,0);for(int i=1;i<=4;i++){V3 b=v3(.05f*i*i*.25f,.29f*i,0);d_beam(d,a,b,.09f-.01f*i,.09f-.01f*i,i&1?0x9B7A4E:0x8A6A42);a=b;}
    for(int i=0;i<8;i++){float t=i*PI/4+.2f;V3 o=v3(cosf(t),0,sinf(t)),r=v3(-o.z,0,o.x);V3 m=vadd(a,v3(o.x*.34f,.12f,o.z*.34f)),e=vadd(a,v3(o.x*.66f,-.16f,o.z*.66f));u32 g=i&1?0x4E9A4B:0x63AC50;
      V3 l=vmad(m,r,.1f),q=vmad(m,r,-.1f);d_tri(d,a,l,q,g);d_tri(d,a,q,l,g);d_tri(d,l,e,q,g);d_tri(d,l,q,e,g);}break;}
  case SC_CACTUS:{u32 g=0x5E9150;d_cyl(d,0,0,.1f,.09f,0,.85f,7,g);d_beam(d,v3(0,.4f,0),v3(.18f,.4f,-.18f),.1f,.1f,g);d_cyl(d,.18f,-.18f,.06f,.05f,.36f,.68f,6,g);d_beam(d,v3(0,.55f,0),v3(-.15f,.55f,.15f),.09f,.09f,g);d_cyl(d,-.15f,.15f,.055f,.045f,.52f,.78f,6,g);break;}
  case SC_SHRUB:d_blob(d,-.1f,.14f,.05f,.22f,.18f,0x5F9A44,var,6);d_blob(d,.15f,.12f,-.08f,.19f,.15f,0x4F8A3D,var+1,6);break;
  case SC_FLOWER:{d->m=s;d_box(d,-.42f,0,-.42f,.42f,.07f,.42f,0x8A5E3C);d_box(d,-.37f,.07f,-.37f,.37f,.085f,.37f,0x4C7F39);
    static const u32 C[5]={0xE9546B,0xF7CF46,0xF4F1F6,0xB56BD0,0xF28A3C};
    for(int i=0;i<16;i++){float x=-.29f+.19f*(i&3)+.05f*hashf(var+i,1),z=-.29f+.19f*(i>>2)+.05f*hashf(var+i,2);d_cbox(d,x,.08f,z,.02f,.09f,.02f,0x3E7A35);d_cbox(d,x,.16f,z,.1f,.06f,.1f,C[(var+(i>>2))%5]);}break;}
  case SC_ROCK:{u32 g=W&&W->biome==2?0xB5764E:0x9A9C98;d_blob(d,-.08f,.1f,0,.28f,.22f,g,var,6);d_blob(d,.22f,.06f,.12f,.16f,.13f,col_mul(g,.93f),var+4,5);break;}
  case SC_FOUNTAIN:{d->m=s;d_cyl(d,0,0,.46f,.46f,0,.14f,12,0xD8D3C4);d_cyl(d,0,0,.39f,.39f,.14f,.145f,12,0x5FC0DA);d_cyl(d,0,0,.08f,.06f,.14f,.5f,8,0xD8D3C4);d_cyl(d,0,0,.1f,.24f,.5f,.58f,10,0xE4DFD0);d_cyl(d,0,0,.2f,.2f,.58f,.585f,10,0x7FD2E6);d_cyl(d,0,0,.04f,.03f,.58f,.76f,6,0xE4DFD0);break;}
  case SC_ARCH:{d->m=s;u32 g=0xBFB6A2;d_box(d,-.42f,0,-.14f,-.2f,1.0f,.14f,g);d_box(d,.2f,0,-.14f,.42f,1.0f,.14f,g);
    for(int i=0;i<5;i++){float a=PI*i/5,b=PI*(i+1)/5;d_beam(d,v3(cosf(a)*.31f,1+sinf(a)*.31f,0),v3(cosf(b)*.31f,1+sinf(b)*.31f,0),.28f,.22f,i&1?col_mul(g,.93f):g);}
    d_blob(d,.3f,.95f,.1f,.12f,.2f,0x5F9A44,var,5);break;}
  case SC_FLAG:{d->m=s;d_cyl(d,0,0,.09f,.07f,0,.06f,8,0x5A5266);d_cyl(d,0,0,.025f,.02f,0,1.4f,6,0xE9E4D8);static const u32 C[4]={0xE4513B,0x2F8F8B,0xF2B632,0x6C5BA7};u32 c=C[var&3];
    for(int k=0;k<2;k++){d_box(d,.02f,.62f+.36f*(1-k),-.012f,.34f,.98f+.36f*(1-k),.012f,k?col_mix(c,0xFFFFFF,.75f):c);}break;}
  }
  d->m=s;
}
static void mesh_furn(Draw*d,int f){ // sits at the -z edge of the tile
  if(f==F_BENCH){d_box(d,-.26f,.13f,-.44f,.26f,.16f,-.3f,0xB57C45);d_box(d,-.26f,.17f,-.46f,.26f,.33f,-.43f,0xB57C45);d_box(d,-.22f,0,-.42f,-.18f,.13f,-.32f,0x3A3F4A);d_box(d,.18f,0,-.42f,.22f,.13f,-.32f,0x3A3F4A);}
  if(f==F_BIN){d_cyl(d,0,-.38f,.065f,.08f,0,.22f,8,0x2F8F6B);d_cyl(d,0,-.38f,.09f,.05f,.22f,.27f,8,0xF2C14E);}
  if(f==F_LAMP){d_cyl(d,0,-.4f,.045f,.03f,0,.1f,6,0x2B2F3A);d_cyl(d,0,-.4f,.018f,.015f,.1f,.82f,5,0x2B2F3A);d_blob(d,0,.88f,-.4f,.08f,.08f,0xFFEFB8,3,6);d_cyl(d,0,-.4f,.09f,.02f,.93f,1.0f,6,0x2B2F3A);}
}

// ---- terrain ------------------------------------------------------------
typedef struct {u32 grass,grass2,rock,earth,bed,water;} Biome;
static const Biome BIO[3]={
 {0x7DB04B,0x8BBB52,0xA2977B,0x8A6440,0xB9A873,0x3FA3C4},
 {0xE3CC8D,0xA9BD62,0xB9A782,0xA8875A,0xCDBE8C,0x35B0BE},
 {0xD69A5C,0xC98A50,0xB4683F,0x9A5434,0xC79A66,0x4AA6B0}};
static u32 ground_col(int x,int z,V3 n){
  const Biome*b=&BIO[W->biome];float f=.6f*hashf(x/5+90,z/5+31)+.4f*hashf(x/2+7,z/2+3);
  u32 c=col_mix(b->grass,b->grass2,f);
  if(W->biome==1){float h=vtxh(x,z)-W->water*STEP;c=col_mix(b->grass,b->grass2,smooth01((h-.3f)/1.2f));}
  c=col_mul(c,((x^z)&1)?1.0f:.965f);
  if(n.y<.93f)c=col_mix(c,b->rock,clampf((.93f-n.y)*5,0,.75f));
  if(tile_low(x,z)<W->water*STEP)c=b->bed;
  return c;
}
static bool is_walk(int x,int z){return INMAP(x,z)&&W->t[TIDX(x,z)].kind!=K_NONE;}
// Does the path surface continue from this tile to its neighbour in direction k?
static bool path_joins(int x,int z,int k){
  int nx=x+DX[k],nz=z+DZ[k];if(!is_walk(nx,nz))return false;
  const Tile*t=&W->t[TIDX(x,z)],*o=&W->t[TIDX(nx,nz)];
  if(t->kind==K_PATH&&o->kind==K_PATH)return true;
  const Tile*q=t->kind==K_QUEUE?t:o;int links=q->var&15,n=(links&1)+(links>>1&1)+(links>>2&1)+(links>>3&1);
  if(t->kind==K_QUEUE&&o->kind==K_QUEUE)return t->var>>k&1;
  return n<=1; // the open end of a queue meets any path
}
static float gy(float x,float z){return ground_at(x,z);}
// quad draped on the ground, lifted by h
static void drape(Draw*d,float x0,float z0,float x1,float z1,float h,u32 c){
  d_quad(d,v3(x0,gy(x0,z0)+h,z0),v3(x0,gy(x0,z1)+h,z1),v3(x1,gy(x1,z1)+h,z1),v3(x1,gy(x1,z0)+h,z0),c);
}
static void mesh_path(Draw*d,int x,int z){
  Tile*t=&W->t[TIDX(x,z)];bool q=t->kind==K_QUEUE;u32 a=q?0x5E86A8:0xD9CBB0,b=q?0x6F97B8:0xCDBD9F,e=q?0x3F5E7C:0xA9977A;
  // Follow the terrain's own two triangles so nothing pokes through.
  float A=vtxh(x,z),B=vtxh(x+1,z),C=vtxh(x+1,z+1),D=vtxh(x,z+1),h=.035f;V3 p0=v3(x,A+h,z),p1=v3(x+1,B+h,z),p2=v3(x+1,C+h,z+1),p3=v3(x,D+h,z+1);
  if(fabsf(A-C)<=fabsf(B-D)){d_tri(d,p0,p2,p1,e);d_tri(d,p0,p3,p2,e);}else{d_tri(d,p0,p3,p1,e);d_tri(d,p1,p3,p2,e);}
  bool flat=A==B&&B==C&&C==D;int n=flat?3:2;float g=.02f;
  for(int i=0;i<n;i++)for(int j=0;j<n;j++){
    float x0=x+(float)i/n+g,x1=x+(float)(i+1)/n-g,z0=z+(float)j/n+g,z1=z+(float)(j+1)/n-g;
    drape(d,x0,z0,x1,z1,.045f,(hash2(x*3+i,z*3+j)&3)==0?b:col_mul(a,.97f+.05f*hashf(x*3+i,z*3+j+99)));
  }
  for(int k=0;k<4;k++){ // kerbs or queue rails on open sides
    int nx=x+DX[k],nz=z+DZ[k];bool open=!path_joins(x,z,k);
    if(q&&INMAP(nx,nz)){Tile*o=&W->t[TIDX(nx,nz)];if(o->ride&&o->ride!=255&&o->part==PART_ENT){int ox,oz;rot_off(W->ride[o->ride-1].rot,0,-1,&ox,&oz);if(nx+ox==x&&nz+oz==z)open=false;}}
    if(!open)continue;
    float cx=x+.5f+DX[k]*.48f,cz=z+.5f+DZ[k]*.48f,rx=DZ[k]*.5f,rz=DX[k]*.5f;V3 l=v3(cx-rx,gy(cx-rx,cz-rz)+.03f,cz-rz),r=v3(cx+rx,gy(cx+rx,cz+rz)+.03f,cz+rz);
    if(q){V3 up=v3(0,.2f,0);d_beam(d,vadd(l,up),vadd(r,up),.025f,.03f,0xF2D27A);d_beam(d,vadd(l,v3(0,.1f,0)),vadd(r,v3(0,.1f,0)),.02f,.02f,0xF2D27A);
      V3 m=vlerp(l,r,.5f);d_cbox(d,l.x,l.y-.02f,l.z,.035f,.25f,.035f,0x34405E);d_cbox(d,m.x,m.y-.02f,m.z,.035f,.25f,.035f,0x34405E);}
    else d_beam(d,vadd(l,v3(0,.015f,0)),vadd(r,v3(0,.015f,0)),.05f,.05f,0xB7A585);
  }
  if(t->furn){int k,side=-1;for(k=0;k<4;k++)if(!path_joins(x,z,(k+2)&3)){side=(k+2)&3;break;}
    if(side<0)side=2;M4 s=d->m;d->m=m_ry(m_move(d->m,x+.5f,gy(x+.5f,z+.5f)+.04f,z+.5f),((side+2)&3)*PI/2);mesh_furn(d,t->furn);d->m=s;}
}
#define CH 16
#define NCH (MAPN/CH)
static void mesh_chunk(Mesh*m,int cx,int cz){
  Draw D,*d=&D;d_mesh(d,m);m->n=0;const Biome*b=&BIO[W->biome];
  for(int z=cz*CH;z<(cz+1)*CH;z++)for(int x=cx*CH;x<(cx+1)*CH;x++){
    float A=vtxh(x,z),B=vtxh(x+1,z),C=vtxh(x+1,z+1),E=vtxh(x,z+1);V3 p0=v3(x,A,z),p1=v3(x+1,B,z),p2=v3(x+1,C,z+1),p3=v3(x,E,z+1);
    V3 t[2][3];if(fabsf(A-C)<=fabsf(B-E)){t[0][0]=p0;t[0][1]=p2;t[0][2]=p1;t[1][0]=p0;t[1][1]=p3;t[1][2]=p2;}else{t[0][0]=p0;t[0][1]=p3;t[0][2]=p1;t[1][0]=p1;t[1][1]=p3;t[1][2]=p2;}
    for(int i=0;i<2;i++){V3 n=vnorm(vcross(vsub(t[i][1],t[i][0]),vsub(t[i][2],t[i][0])));d_tri(d,t[i][0],t[i][1],t[i][2],ground_col(x,z,n));}
    float wy=W->water*STEP-.12f;
    if(tile_low(x,z)<W->water*STEP){float dep=clampf((W->water*STEP-(A+B+C+E)*.25f)*.7f,0,1);
      u32 c=col_mul(col_mix(col_mix(b->water,0xBFEDE6,.45f),col_mul(b->water,.82f),dep),.97f+.06f*hashf(x,z));d_quad(d,v3(x,wy,z),v3(x,wy,z+1),v3(x+1,wy,z+1),v3(x+1,wy,z),c);}
    Tile*q=&W->t[TIDX(x,z)];
    if(q->kind)mesh_path(d,x,z);
    else if(q->scen){d->m=m_move(m_id(),x+.5f,gy(x+.5f,z+.5f)-.02f,z+.5f);mesh_scenery(d,q->scen,q->var);d->m=m_id();}
    else if(!q->ride&&!tile_wet(x,z)&&W->biome!=2&&(hash2(x,z)&7)==0){ // grass tufts
      float gx=x+.2f+.6f*hashf(x,z+5),gz=z+.2f+.6f*hashf(x+5,z),y=gy(gx,gz);u32 c=col_mul(b->grass2,.86f);for(int k=0;k<3;k++){float a=k*2.1f;V3 r=v3(cosf(a)*.05f,0,sinf(a)*.05f);V3 o=v3(gx+r.x,y,gz+r.z);d_tri(d,vadd(o,r),v3(o.x,y+.11f,o.z),vsub(o,r),c);d_tri(d,vsub(o,r),v3(o.x,y+.11f,o.z),vadd(o,r),c);}}
  }
  // cut-away earth sides at the edge of the map
  float base=-3.2f;
  for(int i=0;i<CH;i++)for(int s=0;s<4;s++){
    int x0,z0,x1,z1;if(s==0){if(cz)continue;x0=cx*CH+i;x1=x0+1;z0=z1=0;}else if(s==1){if(cz!=NCH-1)continue;x1=cx*CH+i;x0=x1+1;z0=z1=MAPN;}
    else if(s==2){if(cx)continue;z1=cz*CH+i;z0=z1+1;x0=x1=0;}else{if(cx!=NCH-1)continue;z0=cz*CH+i;z1=z0+1;x0=x1=MAPN;}
    float h0=vtxh(x0,z0),h1=vtxh(x1,z1),w=W->water*STEP-.12f;
    #define SIDE(a0,a1,b0,b1,c) d_quad(d,v3(x0,b0,z0),v3(x0,a0,z0),v3(x1,a1,z1),v3(x1,b1,z1),c)
    if(h0<w||h1<w)SIDE(MAXI(w,h0),MAXI(w,h1),h0,h1,col_mul(b->water,.8f));
    SIDE(h0,h1,h0-.16f,h1-.16f,col_mul(b->grass,.8f));SIDE(h0-.16f,h1-.16f,h0-.95f,h1-.95f,b->earth);SIDE(h0-.95f,h1-.95f,base,base,col_mul(b->earth,.72f+.05f*(hash2(x0,z0)&1)));
    #undef SIDE
  }
}

// ---- booths and stalls --------------------------------------------------
static void mesh_booth(Draw*d,bool exit,u32 c0,u32 c1){
  d_box(d,-.42f,0,-.42f,.42f,.05f,.5f,0xC9BFA8);
  d_box(d,-.4f,.05f,-.3f,-.3f,.72f,.4f,c1);d_box(d,.3f,.05f,-.3f,.4f,.72f,.4f,c1);
  V3 a=v3(-.5f,.7f,-.42f),b=v3(.5f,.7f,-.42f),c=v3(.5f,.7f,.5f),e=v3(-.5f,.7f,.5f),r0=v3(0,1.02f,-.42f),r1=v3(0,1.02f,.5f);
  u32 R=exit?col_mix(c0,0x777777,.35f):c0;
  d_quad(d,a,e,r1,r0,R);d_quad(d,b,r0,r1,c,R);d_tri(d,a,r0,b,col_mul(R,.9f));d_tri(d,c,r1,e,col_mul(R,.9f));d_quad(d,a,b,c,e,col_mul(R,.5f));
  d_box(d,-.2f,.74f,-.46f,.2f,.86f,-.42f,exit?0x8E3B34:0x2F8F5B);
}
static void mesh_stall(Draw*d,int type,const u8*cc){
  const RideType*r=&RT[type];(void)cc;u32 a=r->c0,b=r->c1,c=r->c2;
  if(type==S_LOO||type==S_AID){
    d_box(d,-.44f,0,-.3f,.44f,.72f,.44f,b);d_box(d,-.48f,.72f,-.36f,.48f,.8f,.48f,a);d_box(d,-.34f,0,-.32f,-.1f,.5f,-.29f,c);d_box(d,.1f,0,-.32f,.34f,.5f,-.29f,type==S_LOO?c:col_mul(c,.95f));
    if(type==S_AID){d_box(d,-.05f,.84f,-.06f,.05f,1.14f,.04f,0x3FA66B);d_box(d,-.15f,.94f,-.06f,.15f,1.04f,.04f,0x3FA66B);}
    else{d_cyl(d,-.15f,0,.05f,.05f,.8f,.95f,6,0xF1F1EA);d_cyl(d,.15f,0,.05f,.05f,.8f,.95f,6,0xF1F1EA);}
    return;
  }
  if(type==S_BALLOON){
    d_box(d,-.26f,.12f,-.2f,.26f,.4f,.2f,a);d_box(d,-.3f,.4f,-.24f,.3f,.45f,.24f,b);d_cyl(d,0,0,.02f,.02f,.45f,.7f,5,0x555555);
    static const u32 C[6]={0xE2575B,0xF6D257,0x35B6D6,0x4AA96C,0xF29CB7,0x6C5BA7};
    for(int i=0;i<6;i++){float t=i*PI/3;d_beam(d,v3(0,.6f,0),v3(cosf(t)*.2f,.95f+(i&1)*.15f,sinf(t)*.2f),.008f,.008f,0xEEEEEE);d_blob(d,cosf(t)*.21f,1.05f+(i&1)*.15f,sinf(t)*.21f,.1f,.12f,C[i],i,6);}
    M4 s=d->m;d->m=m_rx(m_move(s,-.29f,.1f,0),0);d_box(d,-.02f,-.1f,-.1f,.02f,.1f,.1f,0x3A3F4A);d_box(d,.56f,-.1f,-.1f,.6f,.1f,.1f,0x3A3F4A);d->m=s;return;
  }
  d_box(d,-.42f,0,-.24f,.42f,.36f,.42f,b);d_box(d,-.45f,.36f,-.36f,.45f,.41f,-.16f,col_mul(b,.86f));
  d_box(d,-.42f,.36f,.3f,.42f,.86f,.42f,b);d_box(d,-.42f,.36f,-.2f,-.36f,.86f,.3f,a);d_box(d,.36f,.36f,-.2f,.42f,.86f,.3f,a);
  for(int i=0;i<6;i++){float x0=-.48f+.16f*i,x1=x0+.16f;u32 k=i&1?0xFFFFFF:a;d_quad(d,v3(x0,.78f,-.46f),v3(x0,.96f,.44f),v3(x1,.96f,.44f),v3(x1,.78f,-.46f),k);d_quad(d,v3(x0,.70f,-.46f),v3(x0,.78f,-.46f),v3(x1,.78f,-.46f),v3(x1,.70f,-.46f),col_mul(k,.9f));}
  if(type==S_SPUDS){d_blob(d,0,1.16f,.1f,.24f,.17f,0xC98F4A,2,7);d_box(d,-.08f,1.28f,.02f,.08f,1.36f,.18f,0xFFF1A8);}
  if(type==S_FIZZ){d_cyl(d,0,.1f,.12f,.17f,.92f,1.32f,9,c);d_cyl(d,0,.1f,.19f,.19f,1.32f,1.36f,9,0xFFFFFF);d_beam(d,v3(.04f,1.34f,.1f),v3(.14f,1.6f,.06f),.035f,.035f,0xF6D257);}
  if(type==S_FROST){d_cyl(d,0,.1f,.03f,.15f,.94f,1.24f,8,0xD9A25A);d_blob(d,0,1.32f,.1f,.18f,.13f,0xFFF7F0,4,7);d_blob(d,0,1.46f,.1f,.12f,.1f,a,5,6);}
  (void)c;
}

// ---- flat rides: static base and moving part ----------------------------
static void mesh_pad(Draw*d,int w,int l,u32 c){d_box(d,-.48f,-.3f,-.48f,w-.52f,.06f,l-.52f,c);}
static void mesh_flat_static(Draw*d,int type,u32 c0,u32 c1,u32 c2){
  const RideType*r=&RT[type];M4 s=d->m;float cx=(r->w-1)*.5f,cz=(r->d-1)*.5f;
  mesh_pad(d,r->w,r->d,type==R_MANOR?0x8A8574:0xC4BBA6);
  // low fence round the pad
  float X1=r->w-.55f,Z1=r->d-.55f;
  if(type!=R_MANOR&&type!=R_BUMP)for(int k=0;k<4;k++){V3 a=k==0?v3(-.45f,.24f,-.45f):k==1?v3(X1,.24f,-.45f):k==2?v3(X1,.24f,Z1):v3(-.45f,.24f,Z1),b=k==0?v3(X1,.24f,-.45f):k==1?v3(X1,.24f,Z1):k==2?v3(-.45f,.24f,Z1):v3(-.45f,.24f,-.45f);
    d_beam(d,a,b,.025f,.03f,c1);int n=k&1?r->d*2:r->w*2;for(int i=0;i<n;i++){V3 p=vlerp(a,b,(float)i/n);d_cbox(d,p.x,.05f,p.z,.03f,.2f,.03f,col_mul(c1,.85f));}}
  d->m=m_move(s,cx,.06f,cz);
  switch(type){
  case R_GALLOP:d_cyl(d,0,0,1.38f,1.38f,0,.08f,18,col_mul(c0,.8f));break;
  case R_HALO:for(int k=-1;k<=1;k+=2){float z=k*.42f;for(int j=-1;j<=1;j+=2)d_beam(d,v3(j*1.25f,0,z*1.5f),v3(0,2.35f,z),.12f,.12f,c1);d_beam(d,v3(-.75f,.95f,z*1.3f),v3(.75f,.95f,z*1.3f),.07f,.07f,c1);}d_beam(d,v3(0,2.35f,-.46f),v3(0,2.35f,.46f),.2f,.2f,col_mul(c1,.8f));break;
  case R_PLUMMET:for(int k=0;k<4;k++){float x=(k&1?1:-1)*.2f,z=(k&2?1:-1)*.2f;d_beam(d,v3(x,0,z),v3(x,6.1f,z),.06f,.06f,c0);}
    for(int i=0;i<12;i++){float y=i*.5f;for(int k=0;k<4;k++){float a=k*PI/2;V3 p=v3(cosf(a)*.2f-sinf(a)*.2f,y,sinf(a)*.2f+cosf(a)*.2f),q=v3(cosf(a)*.2f+sinf(a)*.2f,y+.5f,sinf(a)*.2f-cosf(a)*.2f);d_beam(d,p,q,.035f,.035f,col_mix(c0,0xFFFFFF,.25f));}}
    d_box(d,-.3f,6.05f,-.3f,.3f,6.25f,.3f,c1);d_cyl(d,0,0,.2f,0,6.25f,6.6f,6,c2);d_cyl(d,0,0,.75f,.75f,0,.1f,12,col_mul(c0,.8f));break;
  case R_DANDY:d_cyl(d,0,0,.9f,.8f,0,.14f,14,c2);d_cyl(d,0,0,.22f,.15f,.14f,2.5f,10,c0);break;
  case R_GALLEON:for(int k=-1;k<=1;k+=2)for(int j=-1;j<=1;j+=2)d_beam(d,v3(j*1.05f,0,k*.62f),v3(0,2.35f,k*.55f),.12f,.12f,c1);d_beam(d,v3(0,2.35f,-.62f),v3(0,2.35f,.62f),.14f,.14f,c2);break;
  case R_POTS:d_cyl(d,0,0,1.4f,1.4f,0,.05f,18,col_mul(c0,.75f));break;
  case R_MANOR:{d->m=m_move(s,cx,0,cz);u32 w=c0;d_box(d,-1.25f,.06f,-.95f,1.25f,1.35f,1.2f,w);d_box(d,-.4f,1.35f,-.6f,.5f,2.0f,.6f,col_mul(w,1.1f));
    V3 a=v3(-1.4f,1.32f,-1.1f),b=v3(1.4f,1.32f,-1.1f),c=v3(1.4f,1.32f,1.35f),e=v3(-1.4f,1.32f,1.35f),r0=v3(-.7f,1.95f,.1f),r1=v3(.7f,1.95f,.1f);u32 R=0x3D3A4C;
    d_tri(d,a,e,r0,R);d_tri(d,b,r1,c,R);d_quad(d,a,r0,r1,b,R);d_quad(d,e,c,r1,r0,R);
    d_cyl(d,-.95f,-.75f,.36f,.36f,0,1.9f,8,col_mul(w,1.05f));d_cyl(d,-.95f,-.75f,.48f,0,1.88f,2.75f,8,R);d_cyl(d,.05f,0,.6f,0,2.0f,2.6f,4,R);
    for(int i=0;i<4;i++)d_box(d,-.35f+.42f*i,.62f,-.98f,-.13f+.42f*i,.98f,-.94f,i==1?c2:0x2A2733);d_box(d,.25f,.06f,-1.0f,.65f,.55f,-.94f,0x2A2733);d_box(d,-1.02f,1.2f,-1.13f,-.88f,1.5f,-1.1f,c2);d_box(d,.9f,1.3f,.5f,1.1f,2.15f,.7f,0x6B4A40);
    d_cyl(d,1.2f,-1.2f,.03f,.02f,.05f,.8f,4,0x4A3A30);d_beam(d,v3(1.2f,.5f,-1.2f),v3(1.0f,.85f,-1.1f),.025f,.025f,0x4A3A30);break;}
  case R_COMET:d_beam(d,v3(-.9f,0,.45f),v3(0,2.5f,.35f),.2f,.2f,c0);d_beam(d,v3(.9f,0,.45f),v3(0,2.5f,.35f),.2f,.2f,c0);d_beam(d,v3(0,2.5f,.5f),v3(0,2.5f,.05f),.3f,.3f,c1);d_box(d,-.7f,0,-.55f,.7f,.12f,.1f,col_mul(c0,1.4f));break;
  case R_BUMP:{d_box(d,-1.9f,0,-1.4f,1.9f,.05f,1.4f,0x3C4250);for(int k=0;k<6;k++){float x=-1.85f+1.85f*(k%3),z=k<3?-1.35f:1.35f;d_cbox(d,x,0,z,.1f,1.35f,.1f,c1);}
    for(int k=0;k<4;k++)d_beam(d,k==0?v3(-1.9f,.14f,-1.4f):k==1?v3(1.9f,.14f,-1.4f):k==2?v3(1.9f,.14f,1.4f):v3(-1.9f,.14f,1.4f),k==0?v3(1.9f,.14f,-1.4f):k==1?v3(1.9f,.14f,1.4f):k==2?v3(-1.9f,.14f,1.4f):v3(-1.9f,.14f,-1.4f),.09f,.12f,c2);
    V3 a=v3(-2,1.32f,-1.5f),b=v3(2,1.32f,-1.5f),c=v3(2,1.32f,-.1f),e=v3(-2,1.32f,-.1f);(void)a;(void)b;(void)c;(void)e;
    for(int i=0;i<8;i++){float x0=-2+.5f*i;u32 k=i&1?c1:c2;d_quad(d,v3(x0,1.62f,.35f),v3(x0,1.34f,1.5f),v3(x0+.5f,1.34f,1.5f),v3(x0+.5f,1.62f,.35f),k);d_quad(d,v3(x0+.5f,1.62f,.35f),v3(x0+.5f,1.34f,1.5f),v3(x0,1.34f,1.5f),v3(x0,1.62f,.35f),0x8A7A60);}
    d_beam(d,v3(-1.9f,1.36f,-1.35f),v3(1.9f,1.36f,-1.35f),.08f,.1f,c1);d_beam(d,v3(-1.85f,1.36f,-1.35f),v3(-1.85f,1.6f,.4f),.07f,.07f,c1);d_beam(d,v3(1.85f,1.36f,-1.35f),v3(1.85f,1.6f,.4f),.07f,.07f,c1);break;}
  case R_SLIDE:{d_cyl(d,0,0,.42f,.28f,0,2.5f,10,c0);for(int i=0;i<4;i++){float y0=.3f+i*.62f,r0=.43f-.056f*(y0/1),r1=.43f-.056f*(y0+.3f);d_cyl(d,0,0,r0,r1,y0,y0+.3f,10,c1);}
    d_cyl(d,0,0,.42f,.42f,2.5f,2.56f,10,c2);d_cyl(d,0,0,.24f,.24f,2.56f,2.8f,8,0xFFEFB8);d_cyl(d,0,0,.36f,0,2.8f,3.2f,10,c1);
    int n=40;for(int i=0;i<n;i++){float a=i*2*PI*2.25f/n+.4f,b=(i+1)*2*PI*2.25f/n+.4f,y=.08f+2.2f*i/n,y2=.08f+2.2f*(i+1)/n;V3 p0=v3(cosf(a)*.36f,y,sinf(a)*.36f),p1=v3(cosf(a)*.74f,y,sinf(a)*.74f),q0=v3(cosf(b)*.36f,y2,sinf(b)*.36f),q1=v3(cosf(b)*.74f,y2,sinf(b)*.74f);
      d_quad(d,p0,q0,q1,p1,c2);d_quad(d,p0,p1,q1,q0,col_mul(c2,.6f));V3 u=v3(0,.12f,0);d_quad(d,p1,q1,vadd(q1,u),vadd(p1,u),c1);d_quad(d,vadd(p1,u),vadd(q1,u),q1,p1,col_mul(c1,.85f));if(i%5==0)d_cbox(d,p1.x,0,p1.z,.04f,y,.04f,0x8A8574);}break;}
  }
  d->m=s;
}

static const u32 SHIRT[12]={0xE4513B,0x2F8F8B,0xF2B632,0x6C5BA7,0xF4F1E4,0x35B6D6,0x4AA96C,0xF29CB7,0x34405E,0xE77F2E,0xB9D65A,0x9A3B52};
static const u32 SKIN[6]={0xF3CFB0,0xE2B08A,0xC98E63,0x9C6A45,0x74492E,0x55341F};
static const u32 HAIR[6]={0x2B2320,0x5A3A22,0xA8743A,0xD9B25C,0x8C8C90,0x8E3B26};
// Seated rider: torso, head, and arms up when it gets exciting.
static void draw_rider(Draw*d,float x,float y,float z,int g,bool arms){
  const Guest*q=g>=0?&W->g[g]:0;u32 sh=q?SHIRT[q->shirt]:0xE4513B,sk=q?SKIN[q->skin]:SKIN[1],hr=q?HAIR[q->hair]:HAIR[0];
  d_box(d,x-.055f,y,z-.04f,x+.055f,y+.13f,z+.04f,sh);d_box(d,x-.04f,y+.13f,z-.04f,x+.04f,y+.205f,z+.04f,sk);d_box(d,x-.044f,y+.19f,z-.046f,x+.044f,y+.23f,z+.03f,hr);
  if(arms){d_box(d,x-.085f,y+.09f,z-.015f,x-.06f,y+.27f,z+.015f,sk);d_box(d,x+.06f,y+.09f,z-.015f,x+.085f,y+.27f,z+.015f,sk);}
}
// Moving part, posed from the live physics state; al blends the last two simulation steps.
static void draw_flat(Draw*d,int type,const Flat*f,float al,u32 c0,u32 c1,u32 c2,const s16*rider,int nr){
  const RideType*r=&RT[type];M4 s=d->m;float cx=(r->w-1)*.5f,cz=(r->d-1)*.5f;d->m=m_move(s,cx,.06f,cz);
  float ph=lerpf(f->pa,f->a,al),sp=lerpf(f->pb,f->b,al);bool thrilled=f->g<.4f||f->g>1.8f;
  #define OA(i) lerpf(f->o[i].pa,f->o[i].a,al)
  #define OX(i) lerpf(f->o[i].px,f->o[i].x,al)
  #define OZ(i) lerpf(f->o[i].pz,f->o[i].z,al)
  #define RD(i) ((i)<nr?rider[i]:-1)
  switch(type){
  case R_GALLOP:{d->m=m_ry(d->m,ph);d_cyl(d,0,0,1.32f,1.32f,.08f,.14f,16,0xD8C39A);d_cyl(d,0,0,.3f,.26f,.14f,1.35f,10,c1);d_canopy(d,1.42f,1.32f,1.85f,16,c0,0xFFF6E2);d_cyl(d,0,0,.05f,0,1.85f,2.08f,6,c2);
    static const u32 H[4]={0xF7F2E8,0x8A5A3A,0x3D3A44,0xD9B27A};
    for(int i=0;i<16;i++){float a=i*PI/8,R=i&1?.72f:1.1f,y=.26f+.09f*sinf(ph*3+i*1.7f);M4 q=d->m;d->m=m_move(m_ry(d->m,-a),R,0,0);d_cbox(d,0,.14f,0,.022f,1.2f,.022f,0xE8C860);
      u32 h=H[i%4];d_box(d,-.06f,y,-.15f,.06f,y+.13f,.13f,h);d_box(d,-.035f,y+.1f,.1f,.035f,y+.28f,.19f,h);d_box(d,-.03f,y+.2f,.17f,.03f,y+.28f,.27f,h);for(int l=0;l<4;l++)d_box(d,(l&1?.02f:-.055f),y-.13f,(l&2?.06f:-.13f),(l&1?.055f:-.02f),y,(l&2?.1f:-.09f),h);
      d_box(d,-.065f,y+.12f,-.06f,.065f,y+.15f,.05f,c0);if(RD(i)>=0)draw_rider(d,0,y+.14f,-.01f,RD(i),false);d->m=q;}break;}
  case R_HALO:{d->m=m_move(d->m,0,2.35f,0);M4 hub=d->m;d->m=m_rz(hub,ph);int n=12;float R=1.85f;
    for(int k=-1;k<=1;k+=2)for(int i=0;i<n*2;i++){float a=i*PI/n,b=(i+1)*PI/n;d_beam(d,v3(cosf(a)*R,sinf(a)*R,k*.26f),v3(cosf(b)*R,sinf(b)*R,k*.26f),.055f,.055f,c0);if(!(i&1))d_beam(d,v3(0,0,k*.26f),v3(cosf(a)*R,sinf(a)*R,k*.26f),.025f,.025f,col_mul(c0,.9f));}
    for(int i=0;i<n;i++){float a=i*2*PI/n+ph;d->m=m_move(m_rz(m_move(hub,cosf(a)*R,sinf(a)*R+.2f,0),OA(i)),0,-.32f,0);u32 c=i%3==0?c2:i%3==1?c1:0xE2575B;d_box(d,-.17f,-.24f,-.2f,.17f,-.02f,.2f,c);d_box(d,-.2f,.2f,-.22f,.2f,.25f,.22f,col_mul(c,.9f));d_box(d,-.17f,-.02f,-.02f,-.14f,.2f,.02f,0xEEEEEE);d_box(d,.14f,-.02f,-.02f,.17f,.2f,.02f,0xEEEEEE);
      for(int j=0;j<2;j++)if(RD(i*2+j)>=0)draw_rider(d,-.07f+.14f*j,-.08f,0,RD(i*2+j),false);}break;}
  case R_PLUMMET:{float y=.15f+ph/4;d->m=m_move(d->m,0,y,0);d_box(d,-.34f,.1f,-.34f,.34f,.4f,.34f,c1);for(int i=0;i<12;i++){int f=i/3;M4 q=d->m;d->m=m_move(m_ry(d->m,f*PI/2),(i%3-1)*.2f,0,-.44f);d_box(d,-.085f,.02f,-.1f,.085f,.06f,.1f,c2);d_box(d,-.085f,.02f,.06f,.085f,.4f,.1f,c2);if(RD(i)>=0)draw_rider(d,0,.06f,0,RD(i),thrilled);d->m=q;}break;}
  case R_DANDY:{float y=2.3f+.55f*sp;d_cyl(d,0,0,.12f,.12f,1.6f,y,8,c0);d->m=m_ry(m_rz(m_move(d->m,0,y,0),.10f*sp),ph);d_canopy(d,1.15f,0,.42f,12,c1,0xFFF6E2);d_cyl(d,0,0,.35f,1.1f,-.35f,-.12f,12,c0);d_cyl(d,0,0,.1f,0,.42f,.7f,6,c2);
    for(int i=0;i<24;i++){float a=i*PI/12,R=i&1?.8f:1.05f,sw=OA(i);M4 q=d->m;d->m=m_rz(m_move(m_ry(d->m,a),R,-.12f,0),sw);float L=1.25f;d_box(d,-.006f,-L,-.045f,.006f,0,-.035f,0xDDDDDD);d_box(d,-.006f,-L,.035f,.006f,0,.045f,0xDDDDDD);d_box(d,-.07f,-L-.03f,-.07f,.07f,-L,.07f,i%3==0?c2:i%3==1?c1:c0);if(RD(i)>=0)draw_rider(d,0,-L,0,RD(i),false);d->m=q;}break;}
  case R_GALLEON:{d->m=m_rz(m_move(d->m,0,2.35f,0),ph);for(int k=-1;k<=1;k+=2){d_beam(d,v3(-.6f,-1.6f,k*.3f),v3(0,0,k*.4f),.05f,.05f,c2);d_beam(d,v3(.6f,-1.6f,k*.3f),v3(0,0,k*.4f),.05f,.05f,c2);}
    int n=8;for(int i=0;i<n;i++){float a=-1.0f+2.0f*i/n,b=-1.0f+2.0f*(i+1)/n;float ya=-1.85f+.28f*a*a,yb=-1.85f+.28f*b*b,wa=.34f*(1-.55f*a*a),wb=.34f*(1-.55f*b*b);V3 p0=v3(a*1.3f,ya,-wa),p1=v3(b*1.3f,yb,-wb),q0=v3(a*1.3f,ya+.34f,-wa-.04f),q1=v3(b*1.3f,yb+.34f,-wb-.04f);
      d_quad(d,p0,q0,q1,p1,c0);V3 P0=p0,P1=p1,Q0=q0,Q1=q1;P0.z*=-1;P1.z*=-1;Q0.z*=-1;Q1.z*=-1;d_quad(d,P0,P1,Q1,Q0,c0);d_quad(d,p0,p1,P1,P0,col_mul(c0,.7f));V3 m0=v3(p0.x,ya+.16f,-wa),m1=v3(p1.x,yb+.16f,-wb),M0=v3(p0.x,ya+.16f,wa),M1=v3(p1.x,yb+.16f,wb);d_quad(d,m0,M0,M1,m1,0xB58A57);
      d_beam(d,q0,q1,.04f,.05f,c1);d_beam(d,Q0,Q1,.04f,.05f,c1);for(int j=0;j<3;j++)if(RD(i*3+j)>=0)draw_rider(d,(a+b)*.65f,(ya+yb)*.5f+.16f,-.16f+.16f*j,RD(i*3+j),thrilled);}
    d_cyl(d,0,0,.03f,.02f,-1.7f,-.35f,5,0x6B4A30);d_box(d,-.35f,-1.05f,-.012f,.35f,-.45f,.012f,0xFFF6E2);d_box(d,-.35f,-.85f,-.016f,.35f,-.7f,.016f,c2);d_beam(d,v3(1.28f,-1.4f,0),v3(1.62f,-1.12f,0),.07f,.07f,c1);break;}
  case R_POTS:{d->m=m_ry(d->m,ph);d_cyl(d,0,0,1.33f,1.33f,.05f,.1f,16,c1);d_cyl(d,0,0,.2f,.12f,.1f,.6f,8,c2);d_blob(d,0,.68f,0,.14f,.12f,c1,1,6);static const u32 C[6]={0xE77F67,0x6C5BA7,0x4AA96C,0xF2B632,0x35B6D6,0xE2575B};
    for(int i=0;i<6;i++){float a=i*PI/3;M4 q=d->m;d->m=m_ry(m_move(m_ry(d->m,a),.88f,.1f,0),OA(i));d_cyl(d,0,0,.36f,.36f,0,.03f,10,0xFFFFFF);d_cyl(d,0,0,.2f,.31f,.03f,.26f,10,C[i]);d_cyl(d,0,0,.27f,.27f,.262f,.265f,10,col_mul(C[i],.55f));d_box(d,.29f,.08f,-.03f,.4f,.2f,.03f,C[i]);
      for(int j=0;j<3;j++)if(RD(i*3+j)>=0)draw_rider(d,cosf(j*2.1f)*.16f,.16f,sinf(j*2.1f)*.16f,RD(i*3+j),false);d->m=q;}break;}
  case R_COMET:{d->m=m_rz(m_move(d->m,0,2.5f,-.05f),ph);d_box(d,-.1f,-1.85f,-.12f,.1f,1.2f,.05f,c1);d_box(d,-.28f,1.1f,-.2f,.28f,1.7f,.12f,c2);d->m=m_move(d->m,0,-1.95f,-.1f);d_box(d,-.75f,-.12f,-.3f,.75f,-.04f,.3f,c0);d_box(d,-.75f,-.04f,-.04f,.75f,.26f,.04f,c2);
    for(int i=0;i<16;i++){float x=-.62f+.18f*(i&7),z=i<8?-.15f:.15f;d_box(d,x-.07f,-.04f,z-.07f,x+.07f,0,z+.07f,c1);if(RD(i)>=0)draw_rider(d,x,0,z,RD(i),thrilled);}break;}
  case R_BUMP:for(int i=0;i<10;i++){float x=OX(i)/4,z=OZ(i)/4,a=OA(i);static const u32 C[5]={0xE2575B,0x35B6D6,0xF6D257,0x4AA96C,0xF29CB7};M4 q=d->m;d->m=m_ry(m_move(d->m,x,.05f,z),a);
      d_box(d,-.17f,.02f,-.22f,.17f,.1f,.22f,0x2B2F3A);d_box(d,-.14f,.1f,-.19f,.14f,.2f,.19f,C[i%5]);d_box(d,-.11f,.2f,.06f,.11f,.27f,.17f,C[i%5]);d_box(d,-.01f,.2f,-.19f,.01f,1.2f,-.17f,0x888888);for(int j=0;j<2;j++)if(RD(i*2+j)>=0)draw_rider(d,-.055f+.11f*j,.14f,-.04f,RD(i*2+j),false);d->m=q;}break;
  case R_SLIDE:for(int i=0;i<nr;i++){float u=OX(i)/SLIDE_LEN;if(u<=0||u>=1)continue;float a=2*PI*2.25f*(1-u)+.4f,y=.1f+2.2f*(1-u);M4 q=d->m;d->m=m_move(d->m,cosf(a)*.55f,y,sinf(a)*.55f);draw_rider(d,0,0,0,rider[i],true);d->m=q;}break;
  }
  #undef RD
  #undef OA
  #undef OX
  #undef OZ
  d->m=s;
}

// ---- coaster track and trains ------------------------------------------
static void mesh_track(Draw*d,const Track*k,int style,const u8*col,int from){
  static const u32 PAL[12]={0xE4513B,0x34405E,0xF6D257,0xF2EBDD,0x9A6A3C,0x8E2F2F,0x4AA96C,0x35B6D6,0x6C5BA7,0xF29CB7,0x2F8F8B,0x3A3F4A};
  (void)from;if(k->n<2)return;u32 rail=PAL[col[0]%12],spine=PAL[col[1]%12],sup=PAL[col[2]%12];
  bool wood=style==1;int st=2;float g=wood?.13f:.115f;V3 pl={0},pr={0},pc={0};
  for(int i=0;i<k->n;i+=st){
    if(i+st>=k->n&&i<k->n-1)i=k->n-1;
    const TS_*s=&k->s[i];V3 r=vcross(s->u,s->t),L=vmad(s->p,r,-g),R=vmad(s->p,r,g),C=vmad(s->p,s->u,wood?-.05f:-.13f);
    if(i){
      if(wood){d_beam(d,pl,L,.05f,.05f,rail);d_beam(d,pr,R,.05f,.05f,rail);}
      else{d_beam(d,pl,L,.045f,.045f,rail);d_beam(d,pr,R,.045f,.045f,rail);d_beam(d,pc,C,style==2?.05f:.085f,style==2?.05f:.085f,spine);}
      V3 m=vlerp(vlerp(pl,L,.5f),vlerp(pr,R,.5f),.5f);M4 sv=d->m,mm={r,s->u,s->t,m};d->m=m_mul(sv,mm);
      if(wood)d_box(d,-.2f,-.06f,-.03f,.2f,-.025f,.03f,0xB58A57);else {d_box(d,-g,-.035f,-.018f,g,-.01f,.018f,spine);}
      if(s->fl&PF_CHAIN)d_box(d,-.018f,-.03f,-.1f,.018f,.0f,.1f,0x2B2B30);
      if(s->ty==P_BRAKE||s->ty==P_BLOCK)d_box(d,-.05f,-.03f,-.1f,.05f,.035f,.08f,s->ty==P_BLOCK?0xE4513B:0xC8CCD2);
      if(s->ty==P_BOOST)d_box(d,-.06f,-.03f,-.1f,.06f,.02f,.09f,0x35D6E6);
      d->m=sv;
      if(s->ty==P_STATION){ // platform
        for(int e=-1;e<=1;e+=2){V3 a=vmad(vmad(s->p,r,e*.34f),s->t,-.1f),b=vmad(vmad(s->p,r,e*.34f),s->t,.12f);a.y-=.02f;b.y-=.02f;d_beam(d,a,b,.3f,.1f,0xC9BFA8);}
      }
    }
    pl=L;pr=R;pc=C;
  }
  // supports
  int lastx=-9,lastz=-9;
  for(int i=5;i<k->n;i+=wood?5:12){
    const TS_*s=&k->s[i];int x=(int)floorf(s->p.x),z=(int)floorf(s->p.z);if(!INMAP(x,z)||s->ty==P_STATION)continue;
    if(s->u.y<.35f)continue;
    float gd=ground_at(s->p.x,s->p.z);V3 top=vmad(s->p,s->u,wood?-.07f:-.16f);float h=top.y-gd;if(h<.12f)continue;
    Tile*t=&W->t[TIDX(x,z)];if(t->kind||(t->ride&&t->ride!=255))continue; // leave paths and rides clear
    bool under=false;for(int q=occ_head[TIDX(x,z)];q>=0;q=occ[q].next)if(occ[q].y1<s->p.y-.6f)under=true;
    if(under)continue;
    V3 r=vnorm(v3(s->t.z,0,-s->t.x));
    if(wood){
      V3 a=vmad(top,r,-.17f),b=vmad(top,r,.17f),A=vmad(a,r,-h*.07f),B=vmad(b,r,h*.07f);A.y=B.y=gd-.1f;d_beam(d,A,a,.045f,.045f,sup);d_beam(d,B,b,.045f,.045f,sup);
      int n=(int)(h/.7f)+1;for(int j=0;j<n;j++){float f0=(float)j/n,f1=(float)(j+1)/n;V3 p=vlerp(A,a,f0),q=vlerp(B,b,f1),p2=vlerp(A,a,f1);d_beam(d,p2,q,.03f,.035f,sup);d_beam(d,p,q,.022f,.03f,col_mul(sup,.92f));}
    }else{
      if(x==lastx&&z==lastz)continue;
      lastx=x;lastz=z;
      d_cyl(d,top.x,top.z,.06f,.05f,gd-.1f,top.y,6,sup);d_cbox(d,top.x,gd-.1f,top.z,.22f,.14f,.22f,0xA9A79E);
      if(h>2.5f){V3 f=v3(top.x+r.x*h*.22f,gd-.1f,top.z+r.z*h*.22f);d_beam(d,f,v3(top.x,gd+h*.72f,top.z),.06f,.06f,sup);}
    }
  }
}
static void mesh_station(Draw*d,int style,int w,u32 c0){ // local frame of the ride, roof over the platform
  (void)style;
  for(int i=0;i<w;i++)for(int e=-1;e<=1;e+=2)if(i%2==0||i==w-1)d_cbox(d,i,0,e*.44f,.06f,1.12f,.06f,0xF2EBDD);
  V3 a=v3(-.55f,1.1f,-.56f),b=v3(w-.45f,1.1f,-.56f),c=v3(w-.45f,1.1f,.56f),e=v3(-.55f,1.1f,.56f),r0=v3(-.55f,1.42f,0),r1=v3(w-.45f,1.42f,0);
  int n=w*2;for(int i=0;i<n;i++){float f=(float)i/n,g=(float)(i+1)/n;u32 k=i&1?0xFFF6E2:c0;d_quad(d,vlerp(a,b,f),vlerp(r0,r1,f),vlerp(r0,r1,g),vlerp(a,b,g),k);d_quad(d,vlerp(e,c,g),vlerp(r0,r1,g),vlerp(r0,r1,f),vlerp(e,c,f),k);}
  d_tri(d,a,e,r0,0xF2EBDD);d_tri(d,b,r1,c,0xF2EBDD);d_quad(d,a,b,c,e,0x9A8F7C);
}
static void draw_train(Draw*d,const Track*k,int style,float s,int cars,const s16*rider,int nr,u32 body,u32 trim,bool arms){
  M4 sv=d->m;
  for(int c=0;c<cars;c++){
    V3 p,t,u;float q=s-c*CARLEN;track_at(k,q,&p,&t,&u);V3 r=vcross(u,t);u=vcross(t,r);
    float gd=INMAP((int)p.x,(int)p.z)?ground_at(p.x,p.z):0;V3 g=vmad(p,SUN,-(p.y-gd)/SUN.y);g.y=MAXI(ground_at(g.x,g.z),W->water*STEP-.12f)+.06f;
    V3 fr=vmul(v3(t.x,0,t.z),.29f),sr=vmul(vnorm(v3(t.z,0,-t.x)),.16f);
    if(p.y-gd<6){d_blend(d,vadd(vadd(g,fr),sr),vadd(vsub(g,fr),sr),vsub(vsub(g,fr),sr),0x50182030);d_blend(d,vadd(vadd(g,fr),sr),vsub(vsub(g,fr),sr),vsub(vadd(g,fr),sr),0x50182030);}
    d->m=(M4){r,u,t,vmad(p,u,.03f)};float w=style==2?.13f:.15f;u32 b=c==0?trim:body;
    d_box(d,-w,.02f,-.27f,w,.09f,.27f,0x2B2F3A);d_box(d,-w,.09f,-.26f,w,.17f,.24f,b);d_box(d,-w,.17f,-.27f,w,.31f,-.22f,b);d_box(d,-w,.17f,-.04f,w,.28f,0,b);
    if(c==0){d_quad(d,v3(-w,.17f,.24f),v3(-w*.5f,.13f,.42f),v3(w*.5f,.13f,.42f),v3(w,.17f,.24f),b);d_quad(d,v3(-w,.05f,.24f),v3(w,.05f,.24f),v3(w*.5f,.07f,.42f),v3(-w*.5f,.07f,.42f),b);d_quad(d,v3(-w*.5f,.13f,.42f),v3(-w*.5f,.07f,.42f),v3(w*.5f,.07f,.42f),v3(w*.5f,.13f,.42f),body);d_quad(d,v3(-w,.05f,.24f),v3(-w*.5f,.07f,.42f),v3(-w*.5f,.13f,.42f),v3(-w,.17f,.24f),b);d_quad(d,v3(w,.05f,.24f),v3(w,.17f,.24f),v3(w*.5f,.13f,.42f),v3(w*.5f,.07f,.42f),b);}
    for(int j=0;j<4;j++){int i=c*4+j;if(i<nr&&rider[i]>=0)draw_rider(d,(j&1?.07f:-.07f),.13f,(j<2?.08f:-.15f),rider[i],arms);}
  }
  d->m=sv;
}

// ---- people -------------------------------------------------------------
static void draw_person(Draw*d,float x,float y,float z,int dir,float walk,u32 sh,u32 pa,u32 sk,u32 hr,int item,float dark,bool lod,bool hat){
  static const float C[4]={1,0,-1,0},S[4]={0,1,0,-1};float c=C[dir&3],s=S[dir&3];
  if(d->cam.scale<13*SS)lod=true;
  d->dark=dark;d->m=(M4){{c,0,-s},{0,1,0},{s,0,c},{x,y,z}};
  if(lod){d_box(d,-.055f,0,-.04f,.055f,.16f,.04f,pa);d_box(d,-.065f,.16f,-.045f,.065f,.3f,.045f,sh);d_box(d,-.045f,.3f,-.045f,.045f,.4f,.045f,sk);return;}
  float w=walk>0?sinf(walk)*.055f:0;
  d_box(d,-.055f,0,-.028f+w,-.008f,.16f,.028f+w,pa);d_box(d,.008f,0,-.028f-w,.055f,.16f,.028f-w,pa);
  d_box(d,-.062f,.15f,-.042f,.062f,.3f,.042f,sh);d_box(d,-.09f,.16f,-.025f-w*.8f,-.063f,.29f,.022f-w*.8f,sh);d_box(d,.063f,.16f,-.025f+w*.8f,.09f,.29f,.022f+w*.8f,sh);
  d_box(d,-.043f,.3f,-.043f,.043f,.385f,.043f,sk);d_box(d,-.047f,.365f,-.05f,.047f,.41f,.036f,hr);if(hat)d_box(d,-.047f,.365f,.03f,.047f,.38f,.085f,hr);
  if(item==1){d_box(d,.06f,.2f,.03f,.1f,.25f,.08f,0xC98F4A);}
  else if(item==2){d_box(d,.06f,.19f,.03f,.095f,.27f,.065f,0x35B6D6);}
  else if(item==3){d_box(d,.065f,.19f,.03f,.09f,.24f,.055f,0xD9A25A);d_box(d,.055f,.24f,.02f,.1f,.29f,.065f,0xFFE6EE);}
  else if(item>=4){d_box(d,.08f,.24f,.0f,.085f,.62f,.005f,0xEEEEEE);d_cyl(d,.083f,.002f,.05f,.085f,.6f,.7f,6,SHIRT[item%12]);d_cyl(d,.083f,.002f,.085f,.02f,.7f,.8f,6,SHIRT[item%12]);}
}
static void draw_blobshadow(Draw*d,float x,float y,float z,float r){
  V3 a=v3(x-r,y,z-r*.4f),b=v3(x+r*.5f,y,z-r),c=v3(x+r*1.4f,y,z+r*.4f),e=v3(x,y,z+r);d_blend(d,a,c,b,0x48182030);d_blend(d,a,e,c,0x48182030);
}
static void mesh_gate(Draw*d,u32 c){ // park entrance, 3 wide, faces -z
  for(int k=-1;k<=1;k+=2){d_box(d,k*1.15f-.28f,0,-.4f,k*1.15f+.28f,1.7f,.4f,0xF2EBDD);d_box(d,k*1.15f-.34f,1.7f,-.46f,k*1.15f+.34f,1.8f,.46f,c);d_cyl(d,k*1.15f,0,.34f,0,1.8f,2.5f,8,c);d_box(d,k*1.15f-.14f,.5f,-.43f,k*1.15f+.14f,1.1f,-.4f,0x34405E);}
  for(int i=0;i<8;i++){float a=PI*i/8,b=PI*(i+1)/8;d_beam(d,v3(cosf(a)*.95f,1.35f+sinf(a)*.55f,0),v3(cosf(b)*.95f,1.35f+sinf(b)*.55f,0),.3f,.24f,i&1?0xF6D257:c);}
}
