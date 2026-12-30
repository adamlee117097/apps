// Loop & Ledger - camera, tools, drawing of moving things, and the interface.
#include "world.h"
#include "font.h"

// ---- input --------------------------------------------------------------
enum{KEY_ESC=27,KEY_SPACE=32,KEY_ENTER=13,KEY_BACK=8,KEY_LEFT=256,KEY_RIGHT,KEY_UP,KEY_DOWN,KEY_F3,KEY_F5,KEY_F9,KEY_F11,KEY_DEL,KEY_SHIFT,KEY_CTRL,KEY_N=300};
static struct {float mx,my,pmx,pmy;bool down[3],press[3],rel[3];float wheel;bool key[KEY_N];int kq[32],nk;} In;
static void in_mouse(float x,float y){In.mx=x;In.my=y;}
static void in_button(int b,bool d){if(d&&!In.down[b])In.press[b]=true;if(!d&&In.down[b])In.rel[b]=true;In.down[b]=d;}
static void in_wheel(float d){In.wheel+=d;}
static void in_key(int k,bool d){if(k<0||k>=KEY_N)return;if(d&&In.nk<32&&(!In.key[k]||k==KEY_BACK||k==KEY_ENTER))In.kq[In.nk++]=k;In.key[k]=d;}   // only these two repeat while held
static bool hit_key(int k){for(int i=0;i<In.nk;i++)if(In.kq[i]==k)return true;return false;}

// ---- state --------------------------------------------------------------
enum{T_NONE,T_PATH,T_QUEUE,T_RIDE,T_SCEN,T_FURN,T_RAISE,T_LOWER,T_FLAT,T_DOZE,T_STAFF,T_TRACK};
enum{TAB_NONE,TAB_PATHS,TAB_RIDES,TAB_COASTERS,TAB_STALLS,TAB_SCENERY,TAB_LAND,TAB_STAFF,TAB_LEDGER,TAB_PARK,TAB_N};
enum{SEL_NONE,SEL_RIDE,SEL_GUEST,SEL_STAFF};
static struct {
  bool title;int speed;float acc,alpha;int tab,tool,toolarg,rot,brush;int sel,selid;bool follow;
  int hx,hz;bool hover;V3 hpos;bool drag;int dx,dz;s16 px[200],pz[200];int np;bool pok;int pcost;const char*why;
  int tslope,tside,trad,tspec;bool tbank;int tride;float ttest;RunRes est;bool estok;
  char toast[96];float toastt;int toastgood;bool perf,menu;bool aa;int design;
  float ms[6],fms[240];int fi;float time;int ledpage;bool uiover,uihot;bool wasover;
  float scroll;int confirm,askstart;bool own,savebad;u32 mark0;int month0;int tkeep;const char*warn;   // askstart: scenario+1 to restart; own: this park already owns its autosave slot; mark0, month0: the park as it was started or loaded; tkeep: track pieces older than this visit to the builder
} G={.title=true,.speed=1,.alpha=1};
static View V;static Cam cam,camt;static bool cam_init;static float lsun=-1;   // lsun: light level the cached picture was drawn with
// Lost the keyboard and mouse: let go of everything without acting on it.
static void in_release(void){memset(In.key,0,sizeof In.key);memset(In.down,0,sizeof In.down);memset(In.press,0,sizeof In.press);memset(In.rel,0,sizeof In.rel);In.nk=0;G.drag=false;}
static void toast(int good,const char*f,...){va_list a;va_start(a,f);vsnprintf(G.toast,sizeof G.toast,f,a);va_end(a);G.toastt=3.2f;G.toastgood=good;}

// One autosave and one saved park for each scenario, so looking at another park never costs the last one.
static const char*slot(const char*kind,int sc){static char b[4][16];static int k;k=(k+1)&3;snprintf(b[k],16,"%s%d",kind,sc);return b[k];}
// What the player has made of the park, ignoring what guests and time do by themselves.
static u32 park_mark(void){
  u32 h=2166136261u;
  #define MIX(v) h=(h^(u32)(v))*16777619u
  for(int i=0;i<MAPN*MAPN;i++){const Tile*t=&W->t[i];MIX(t->kind|t->scen<<8|t->furn<<16|(u32)t->ride<<24);}
  for(int z=0;z<=MAPN;z++)for(int x=0;x<=MAPN;x++)MIX(W->vh[z][x]);
  for(int i=0;i<MAXRIDE;i++)if(W->ride[i].used){const Ride*r=&W->ride[i];MIX(i);MIX(r->price);MIX(r->state==RS_CLOSED);MIX(r->col[0]|r->col[1]<<8|r->col[2]<<16);}
  for(int i=0;i<MAXCOAST;i++)if(W->co[i].used){MIX(W->co[i].np);MIX(W->co[i].trains);}
  for(int i=0;i<MAXSTAFF;i++)MIX(W->st[i].used);
  MIX(W->gatefee);MIX(W->loan);MIX(W->rlevel);MIX(W->led[0][L_LOAN]);
  #undef MIX
  return h;
}
static bool save_copy(const char*from,const char*to){
  char p[600],q[600];snprintf(p,sizeof p,"%s%s.park",plat_save_dir(),from);snprintf(q,sizeof q,"%s%s.park",plat_save_dir(),to);FILE*f=fopen(p,"rb");if(!f)return true;
  size_t n=sizeof(World)+4;u8*b=malloc(n);n=fread(b,1,n,f);fclose(f);bool ok=plat_atomic_write(q,b,n);free(b);return ok;
}
// A park that was only looked at saves nothing. The first time a new or older park takes over a scenario's autosave,
// the one it replaces is kept as "replaced" and offered on the title screen.
static bool autosave(void){
  if(!W||G.title)return true;const char*n=slot("auto",W->scenario);
  if(!G.own){if(W->month==G.month0&&park_mark()==G.mark0)return true;if(!save_copy(n,"replaced"))return false;}
  if(!world_save(n))return false;G.own=true;return true;
}

// ---- 2D drawing ---------------------------------------------------------
static float UI=1;
#define PX(v) ((int)((v)*UI+.5f))
static u32*fb;static int fbw,fbh;static int cx0,cy0,cx1,cy1;
static void clip_all(void){cx0=cy0=0;cx1=fbw;cy1=fbh;}
static void clip_to(int x,int y,int w,int h){cx0=MAXI(0,x);cy0=MAXI(0,y);cx1=MINI(fbw,x+w);cy1=MINI(fbh,y+h);}
static inline u32 blend(u32 d,u32 s,u32 a){u32 ia=256-a;u32 rb=(((d&0xFF00FF)*ia+(s&0xFF00FF)*a)>>8)&0xFF00FF,g=(((d&0xFF00)*ia+(s&0xFF00)*a)>>8)&0xFF00;return rb|g;}
static void fill(int x,int y,int w,int h,u32 c,int a){int x1=MINI(x+w,cx1),y1=MINI(y+h,cy1);x=MAXI(x,cx0);y=MAXI(y,cy0);for(int j=y;j<y1;j++){u32*p=fb+(size_t)j*fbw;if(a>=256)for(int i=x;i<x1;i++)p[i]=c;else for(int i=x;i<x1;i++)p[i]=blend(p[i],c,a);}}
static void round_rect(int x,int y,int w,int h,int r,u32 c,int a){
  r=MINI(r,MINI(w,h)/2);fill(x,y+r,w,h-2*r,c,a);
  for(int j=0;j<r;j++){float dy=r-j-.5f,dx=r-sqrtf(MAXI(0,r*r-dy*dy));int i=(int)dx;int ea=(int)((1-(dx-i))*a);
    fill(x+i+1,y+j,w-2*i-2,1,c,a);fill(x+i+1,y+h-1-j,w-2*i-2,1,c,a);
    fill(x+i,y+j,1,1,c,ea);fill(x+w-1-i,y+j,1,1,c,ea);fill(x+i,y+h-1-j,1,1,c,ea);fill(x+w-1-i,y+h-1-j,1,1,c,ea);}
}
static const Font*font_get(int face,float px){const Font*b=0;float bd=1e9f;for(int i=0;i<NFONTS;i++)if(FONTS[i].face==face){float d=fabsf(FONTS[i].px-px*UI);if(d<bd){bd=d;b=&FONTS[i];}}return b;}
static int text_w(const Font*f,const char*s){int w=0;for(;*s;s++){int c=(u8)*s-32;if(c>=0&&c<95)w+=f->g[c].adv;}return w;}
static int text(const Font*f,int x,int y,const char*s,u32 col){
  for(;*s;s++){int c=(u8)*s-32;if(c<0||c>=95)continue;const Glyph*g=&f->g[c];const u8*b=FONT_BITS+g->off;
    int gx=x+g->x,gy=y+g->y;for(int j=0;j<g->h;j++){int Y=gy+j;if(Y<cy0||Y>=cy1)continue;u32*p=fb+(size_t)Y*fbw;const u8*q=b+j*g->w;for(int i=0;i<g->w;i++){int X=gx+i;if(q[i]&&X>=cx0&&X<cx1)p[X]=blend(p[X],col,q[i]+(q[i]>>7));}}
    x+=g->adv;}
  return x;
}
static int text_wrap(const Font*f,int x,int y,int w,const char*s,u32 col){ // returns next y
  char line[160];int n=0,last=-1;line[0]=0;const char*start=s;(void)start;
  while(1){char c=*s;if(c&&n<158){line[n++]=c;line[n]=0;if(c==' ')last=n-1;}
    if(!c){if(n)text(f,x,y,line,col);return y+(n?f->line:0);}
    if(text_w(f,line)>w&&last>0){char rest[160];line[last]=0;strcpy(rest,line+last+1);text(f,x,y,line,col);y+=f->line;strcpy(line,rest);n=(int)strlen(line);last=-1;for(int i=0;i<n;i++)if(line[i]==' ')last=i;}
    s++;}
}
enum{C_BG=0x2A2238,C_BG2=0x3A3050,C_BG3=0x4B3F66,C_LINE=0x5C4F7A,C_TXT=0xFBF3E2,C_DIM=0xB9ABCF,C_YEL=0xF6C945,C_COR=0xF0604D,C_GRN=0x5BC27A,C_INK=0x2A2238};
// What the interface covered in the last frame, tested against where the mouse is now. A click that lands in the
// same frame as the move still goes to the right layer.
static int cov[2][48][4],ncov[2],covk;
static void cover(int x,int y,int w,int h){int n=ncov[covk];if(n<48){int*c=cov[covk][n];c[0]=x;c[1]=y;c[2]=w;c[3]=h;ncov[covk]++;}if(In.mx>=x&&In.mx<x+w&&In.my>=y&&In.my<y+h)G.uiover=true;}
static bool covered(void){for(int i=0;i<ncov[covk];i++){int*c=cov[covk][i];if(In.mx>=c[0]&&In.mx<c[0]+c[2]&&In.my>=c[1]&&In.my<c[1]+c[3])return true;}return false;}
static void panel(int x,int y,int w,int h){round_rect(x+PX(3),y+PX(5),w,h,PX(10),0x120C1C,70);round_rect(x,y,w,h,PX(10),C_BG,250);cover(x,y,w,h);}
static bool over(int x,int y,int w,int h){return In.mx>=x&&In.mx<x+w&&In.my>=y&&In.my<y+h&&In.mx>=cx0&&In.mx<cx1&&In.my>=cy0&&In.my<cy1;}
static const char*tip;static char tipbuf[160];
static bool click(int x,int y,int w,int h){if(!over(x,y,w,h))return false;G.uihot=true;if(In.press[0]){In.press[0]=false;sfx(SFX_CLICK,.35f);return true;}   // one click, one button
  return false;}
enum{B_NORM,B_ON,B_OFF,B_GO,B_BAD};
static bool button(int x,int y,int w,int h,const char*s,int st){
  bool hv=st!=B_OFF&&over(x,y,w,h);u32 c=st==B_ON?C_YEL:st==B_GO?C_GRN:st==B_BAD?C_COR:C_BG3;if(hv)c=col_mix(c,0xFFFFFF,.16f);
  round_rect(x,y,w,h,PX(6),c,st==B_OFF?90:256);const Font*f=font_get(0,14);while(text_w(f,s)>w-PX(6)&&f>FONTS&&f[-1].face==0)f--;
  text(f,x+(w-text_w(f,s))/2,y+(h-f->line)/2,s,st==B_ON||st==B_GO||st==B_BAD?C_INK:st==B_OFF?C_DIM:C_TXT);
  return st!=B_OFF&&click(x,y,w,h);
}
static void bar(int x,int y,int w,int h,float v,u32 c){round_rect(x,y,w,h,h/2,C_BG3,256);int q=(int)(w*clampf(v,0,1));if(q>=h)round_rect(x,y,q,h,h/2,c,256);}
static const char*money(s64 c){static char b[16][32];static int k;k=(k+1)%16;bool n=c<0;if(n)c=-c;s64 d=c/100;char t[24];int i=0;do{if(i%4==3)t[i++]=',';t[i++]='0'+d%10;d/=10;}while(d);char*o=b[k];if(n)*o++='-';*o++='$';while(i)*o++=t[--i];if(c<10000&&c%100){sprintf(o,".%02d",(int)(c%100));}else *o=0;return b[k];}

// ---- 3D thumbnails for the catalogue ------------------------------------
enum{TN_RIDE=0,TN_SCEN=100,TN_FURN=120,TN_STAFF=130,TN_PATH=140,TN_QUEUE,TN_UP,TN_DOWN,TN_FLAT,TN_DOZE,TN_LEDGER,TN_PARK};
typedef struct {int id,w,h;u32*p;} Thumb;static Thumb thumbs[128];static int nthumb;
static void thumb_model(Draw*d,int id,float*size,float*mid){
  *size=1.3f;*mid=.4f;
  if(id<R_N){const RideType*r=&RT[id];
    if(r->kind==RK_STALL){d->m=m_ry(d->m,.0f);mesh_stall(d,id,0);*size=1.7f;*mid=.6f;}
    else if(r->kind==RK_COASTER){Track k={0};Piece p[4]={{.type=P_STRAIGHT,.s0=0,.s1=1,.hy=2},{0},{0},{0}};int st=id-R_STEEL;s16 x=0,z=0,y=2;u8 dr=0;s8 s=0;
        int plan[4]={1,1,0,0};for(int i=0;i<3;i++){Piece q={.type=P_STRAIGHT,.s0=s,.s1=plan[i],.hx=x,.hz=z,.hy=y,.dir=dr};if(i==2){q.type=P_TURN;q.s0=q.s1=s;q.rad=0;q.side=1;q.flags=PF_BANK;}p[i]=q;piece_end(&q,&x,&z,&y,&dr,&s);}
        if(st==0){p[0]=(Piece){.type=P_LOOP,.side=1,.hy=2};track_build(&k,p,1,false);*size=5.6f;*mid=2.4f;d->m=m_move(d->m,-.5f,0,-1.5f);}else{track_build(&k,p,3,false);*size=st==2?3.6f:4.0f;*mid=1.3f;d->m=m_move(d->m,-.8f,0,-1.8f);}
        static const u8 CC[3][3]={{2,0,3},{3,4,4},{6,9,2}};
        // draw without world lookups: rails only, supports to y=0
        World*real=W;static World*tmp;if(!tmp){tmp=calloc(1,sizeof(World));}W=tmp;W->water=-9;mesh_track(d,&k,st,CC[st],0);s16 none[1]={-1};draw_train(d,&k,st,k.len*(st==0?.42f:.62f),2,none,0,RT[id].c0,RT[id].c2,false);W=real;free(k.s);}
    else{*size=MAXI(r->w,r->h)*1.05f+.3f;*mid=r->h*.42f;d->m=m_move(d->m,-(r->w-1)*.5f,0,-(r->d-1)*.5f);mesh_flat_static(d,id,r->c0,r->c1,r->c2);static Flat f;flat_init(id,&f,3);f.a=id==R_PLUMMET?12:id==R_COMET?2.4f:id==R_GALLEON?.95f:.4f;f.b=1;if(id==R_DANDY)for(int i=0;i<24;i++)f.o[i].a=.7f;draw_flat(d,id,&f,1,r->c0,r->c1,r->c2,0,0);}
  }else if(id>=TN_SCEN&&id<TN_SCEN+SC_N){World*real=W;static World*tmp;if(!tmp)tmp=calloc(1,sizeof(World));W=tmp;mesh_scenery(d,id-TN_SCEN,3);W=real;*size=MAXI(1.0f,SCEN[id-TN_SCEN].h*.95f+.3f);*mid=SCEN[id-TN_SCEN].h*.45f;}
  else if(id>=TN_FURN&&id<TN_FURN+F_N){d->m=m_move(d->m,0,0,.38f);mesh_furn(d,id-TN_FURN);*size=id==TN_FURN+F_LAMP?1.2f:.7f;*mid=id==TN_FURN+F_LAMP?.5f:.15f;}
  else if(id>=TN_STAFF&&id<TN_STAFF+3){int t=id-TN_STAFF;static const u32 C[3]={0x4AA96C,0x4F7FC0,0xE2575B};draw_person(d,0,0,0,2,.6f,C[t],t==2?0xF6D257:0x7A86A0,SKIN[t*2],t==0?0xF2C14E:t==1?0xE77F2E:0x6C5BA7,t==2?9:0,1,false,true);if(t==0)d_beam(d,v3(-.1f,0,-.16f),v3(-.12f,.34f,-.02f),.018f,.018f,0xB57C45);*size=.60f;*mid=.24f;}
  else switch(id){
    case TN_PATH:case TN_QUEUE:{u32 a=id==TN_PATH?0xD9CBB0:0x5E86A8;d_box(d,-.6f,-.12f,-.6f,.6f,0,.6f,0x7DB04B);for(int i=0;i<3;i++)for(int j=0;j<3;j++)d_box(d,-.58f+.39f*i,0,-.58f+.39f*j,-.22f+.39f*i,.05f,-.22f+.39f*j,(i+j)&1?a:col_mul(a,1.08f));if(id==TN_QUEUE)for(int k=-1;k<=1;k+=2){d_beam(d,v3(k*.55f,.28f,-.58f),v3(k*.55f,.28f,.58f),.05f,.05f,0xF2D27A);for(int i=0;i<3;i++)d_cbox(d,k*.55f,0,-.55f+.55f*i,.06f,.3f,.06f,0x34405E);}*size=1.55f;*mid=.05f;break;}
    case TN_UP:case TN_DOWN:case TN_FLAT:{float h=id==TN_FLAT?.0f:id==TN_UP?.5f:-.35f;V3 a=v3(-.6f,0,-.6f),b=v3(.6f,0,-.6f),c=v3(.6f,0,.6f),e=v3(-.6f,0,.6f),t=v3(0,h,0);u32 g=0x7DB04B;d_tri(d,a,t,b,g);d_tri(d,b,t,c,g);d_tri(d,c,t,e,g);d_tri(d,e,t,a,g);d_quad(d,v3(-.6f,-.3f,-.6f),a,b,v3(.6f,-.3f,-.6f),0x8A6440);d_quad(d,v3(.6f,-.3f,-.6f),b,c,v3(.6f,-.3f,.6f),0x8A6440);d_quad(d,v3(-.6f,-.3f,.6f),e,a,v3(-.6f,-.3f,-.6f),0x8A6440);d_quad(d,v3(.6f,-.3f,.6f),c,e,v3(-.6f,-.3f,.6f),0x8A6440);
      if(id!=TN_FLAT){float y=id==TN_UP?.75f:.55f,s=id==TN_UP?1:-1;d_cyl(d,0,0,s>0?.2f:0.001f,s>0?0:.2f,y,y+.22f,4,C_YEL);d_cbox(d,0,s>0?y-.18f:y+.22f,0,.12f,.18f,.12f,C_YEL);}*size=1.55f;*mid=.15f;break;}
    case TN_DOZE:{d->m=m_ry(d->m,.5f);d_box(d,-.3f,.0f,-.4f,-.18f,.2f,.4f,0x2B2F3A);d_box(d,.18f,0,-.4f,.3f,.2f,.4f,0x2B2F3A);d_box(d,-.2f,.12f,-.36f,.2f,.36f,.36f,0xF2B632);d_box(d,-.16f,.36f,.02f,.16f,.66f,.32f,0xF2B632);d_box(d,-.13f,.42f,0,.13f,.6f,.03f,0x7FC4D9);d_box(d,-.4f,0,-.6f,.4f,.3f,-.5f,0xC8CCD2);*size=1.25f;*mid=.28f;break;}
    case TN_LEDGER:{d_box(d,-.45f,0,-.34f,.45f,.12f,.34f,0xB33A3A);d_box(d,-.42f,.1f,-.31f,.43f,.14f,.31f,0xFFF6E2);d_box(d,-.36f,.14f,-.2f,-.2f,.24f,-.04f,C_GRN);d_box(d,-.1f,.14f,-.2f,.06f,.36f,-.04f,C_YEL);d_box(d,.16f,.14f,-.2f,.32f,.5f,-.04f,C_COR);*size=1.15f;*mid=.18f;break;}
    case TN_PARK:mesh_gate(d,0xF0604D);*size=3.3f;*mid=1.1f;break;
  }
}
static Thumb*thumb(int id,int w,int h){
  static float tui;if(tui!=UI){for(int i=0;i<nthumb;i++){free(thumbs[i].p);thumbs[i].p=0;}nthumb=0;tui=UI;}
  for(int i=0;i<nthumb;i++)if(thumbs[i].id==id&&thumbs[i].w==w&&thumbs[i].h==h)return &thumbs[i];
  Thumb*t=nthumb<128?&thumbs[nthumb++]:&thumbs[0];free(t->p);t->id=id;t->w=w;t->h=h;t->p=malloc(4*w*h);
  const int S3=3;int W3=w*S3,H3=h*S3;u32*c=malloc(4*W3*H3);float*z=malloc(4*W3*H3);for(int i=0;i<W3*H3;i++){c[i]=0;z[i]=1e8f;}
  Mesh m={0};Draw d;d_mesh(&d,&m);float size,mid;d.m=m_ry(m_id(),0);thumb_model(&d,id,&size,&mid);
  Cam k={.c=v3(0,mid,0),.yaw=(id>=TN_RIDE&&id<R_N&&RT[id].kind==RK_COASTER)?-1.0f:.6f,.pitch=.42f,.w=W3,.h=H3};k.scale=MINI(W3,H3*1.25f)/(size*1.12f);cam_update(&k);
  for(int i=0;i<m.n;i++){V3 a=cam_proj(&k,m.t[i].a),b=cam_proj(&k,m.t[i].b),e=cam_proj(&k,m.t[i].c);float ar=(b.x-a.x)*(e.y-a.y)-(e.x-a.x)*(b.y-a.y);if(ar<=0)continue;
    STri s={{a.x,b.x,e.x},{a.y,b.y,e.y},0,0,0,m.t[i].lit|0xFF000000u,0};s.zx=((b.z-a.z)*(e.y-a.y)-(e.z-a.z)*(b.y-a.y))/ar;s.zy=((e.z-a.z)*(b.x-a.x)-(b.z-a.z)*(e.x-a.x))/ar;s.za=a.z-s.zx*a.x-s.zy*a.y;raster(&s,c,z,0,0,W3,H3,W3);}
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){int r=0,g=0,b=0,a=0;for(int j=0;j<S3;j++)for(int i=0;i<S3;i++){u32 q=c[(y*S3+j)*W3+x*S3+i];if(q>>24){r+=(q>>16)&255;g+=(q>>8)&255;b+=q&255;a++;}}
    t->p[y*w+x]=a?((u32)(a*255/(S3*S3))<<24)|RGB(r/a,g/a,b/a):0;}
  free(c);free(z);free(m.t);return t;
}
static void draw_thumb(int id,int x,int y,int w,int h,int al){Thumb*t=thumb(id,w,h);for(int j=0;j<h;j++){int Y=y+j;if(Y<cy0||Y>=cy1)continue;for(int i=0;i<w;i++){int X=x+i;if(X<cx0||X>=cx1)continue;u32 q=t->p[j*w+i];u32 a=(q>>24)*al>>8;if(a){u32*p=&fb[(size_t)Y*fbw+X];*p=blend(*p,q&0xFFFFFF,a+(a>>7));}}}}

// ---- static scene -------------------------------------------------------
static Mesh chm[NCH*NCH],ridem,trackm[MAXCOAST];static const Mesh*mlist[NCH*NCH+MAXCOAST+1];
static int chq[NCH*NCH],nchq,nmlist;static float ms_scene[3];
static void chunk_job(void*c,int i,int w){(void)c;(void)w;mesh_chunk(&chm[chq[i]],chq[i]%NCH,chq[i]/NCH);}
static void track_job(void*c,int i,int w){(void)c;(void)w;Draw d;trackm[i].n=0;if(!W->co[i].used)return;d_mesh(&d,&trackm[i]);int r;for(r=0;r<MAXRIDE;r++)if(W->ride[r].used&&W->ride[r].coaster==i+1)break;if(r<MAXRIDE)mesh_track(&d,&TK[i],W->co[i].style,W->ride[r].col,0);}
static M4 ride_mat(const Ride*r){return m_ry(m_move(m_id(),r->x+.5f,r->h*STEP,r->z+.5f),r->rot*PI/2);}
static void scene_rebuild(void){
  double t0=plat_time();if(rides_dirty){V.gen++;memset(shd_dirty,1,sizeof shd_dirty);}
  nchq=0;for(int i=0;i<NCH*NCH;i++)if(chunk_dirty[i]){chq[nchq++]=i;chunk_dirty[i]=0;}
  // tiles that can show a changed chunk, or a shadow it casts, are redrawn; the rest stay cached
  #define DIRTY_BOX() for(int i=0;i<nchq;i++){const Mesh*m=&chm[chq[i]];if(m->n){view_invalidate(&V,&cam,vsub(m->lo,v3(1,1,1)),vadd(m->hi,v3(3,0,3)));shadow_invalidate(m->lo,m->hi);}}
  DIRTY_BOX();jobs_run(chunk_job,0,nchq);DIRTY_BOX();
  if(rides_dirty){
    rides_dirty=false;ridem.n=0;Draw D,*d=&D;d_mesh(d,&ridem);
    d->m=m_ry(m_move(m_id(),W->gatex+.5f,W->vh[1][W->gatex]*STEP,.5f),0);mesh_gate(d,W->biome==1?0x2FA6B8:W->biome==2?0xB5502F:0xF0604D);
    static const u32 PAL[12]={0xE4513B,0x34405E,0xF6D257,0xF2EBDD,0x9A6A3C,0x8E2F2F,0x4AA96C,0x35B6D6,0x6C5BA7,0xF29CB7,0x2F8F8B,0x3A3F4A};
    for(int i=0;i<MAXRIDE;i++){Ride*r=&W->ride[i];if(!r->used)continue;const RideType*T=&RT[r->type];M4 m=ride_mat(r);d->m=m;
      if(T->kind==RK_STALL){mesh_stall(d,r->type,r->col);continue;}
      if(T->kind==RK_COASTER)mesh_station(d,r->type-R_STEEL,T->w,PAL[r->col[0]]);else mesh_flat_static(d,r->type,T->c0,T->c1,T->c2);
      u32 bc=T->kind==RK_COASTER?PAL[r->col[0]]:T->c1;d->m=m_move(m,T->ent,0,-1);mesh_booth(d,false,bc,0xF2EBDD);d->m=m_move(m,T->ext,0,-1);mesh_booth(d,true,bc,0xF2EBDD);}
    jobs_run(track_job,0,MAXCOAST);
  }
  ms_scene[0]=(float)(plat_time()-t0)*1000;int n=0;for(int i=0;i<NCH*NCH;i++)mlist[n++]=&chm[i];
  mlist[n++]=&ridem;for(int i=0;i<MAXCOAST;i++)if(trackm[i].n)mlist[n++]=&trackm[i];
  nmlist=n;shadow_build(mlist,n);ms_scene[1]=(float)(plat_time()-t0)*1000-ms_scene[0];
}

// ---- moving scene -------------------------------------------------------
static bool visible(const Cam*k,V3 p,float r){V3 q=cam_proj(k,p);float m=r*k->scale;return q.x>-m&&q.y>-m&&q.x<k->w+m&&q.y<k->h+m;}
#define GB 96
typedef struct {int kind,i;} DynItem;static DynItem dynq[400];static int ndyn;
static void dyn_job(void*ctx,int item,int w){
  (void)ctx;Draw D,*d=&D;d_draw(d,&V,w,&cam);DynItem q=dynq[item];float al=G.alpha,cloud=lerpf(.80f,1,g_sun);
  if(q.kind==0)for(int i=q.i;i<MINI(q.i+GB,W->ng);i++){
    Guest*g=&W->g[i];if(!g->used||g->state==G_RIDE)continue;
    float x=lerpf(g->px,g->x,al),z=lerpf(g->pz,g->z,al),y=ground_at(x,z)+.045f;V3 p=v3(x,y,z);if(!visible(&cam,p,.6f))continue;
    float lit=shadow_at(v3(x,y+.2f,z));bool mv=fabsf(g->x-g->px)+fabsf(g->z-g->pz)>.002f;
    static const u32 PANTS[5]={0x34405E,0x5A4A3E,0x6B7280,0x2B2F3A,0x9A8A66};
    if(lit>0&&g_sun>.5f)draw_blobshadow(d,x,y+.012f,z,.085f);
    draw_person(d,x,g->state==G_SIT?y+.04f:y,z,g->dir,mv?W->tick*.42f+i*1.3f+al*.42f:0,SHIRT[g->shirt],PANTS[g->pants],SKIN[g->skin],HAIR[g->hair],g->item,(lit>0?1:.68f)*cloud,false,g->hat);
    if(W->wet>.5f&&(i%3)==0){d->m=m_move(m_id(),x,y+.5f,z);d->dark=cloud;d_cyl(d,0,0,.17f,.01f,0,.09f,8,SHIRT[(g->shirt+3)%12]);}
  }
  else if(q.kind==1){Ride*r=&W->ride[q.i];const RideType*T=&RT[r->type];if(T->kind!=RK_FLAT)return;V3 c=v3(r->x+.5f,r->h*STEP+1.5f,r->z+.5f);if(!visible(&cam,c,6))return;d->dark=cloud;d->m=ride_mat(r);
    draw_flat(d,r->type,&W->fl[q.i],r->run?al:1,T->c0,T->c1,T->c2,r->rider,r->nr);
    if(r->state==RS_BROKEN){d->m=m_move(ride_mat(r),(T->w-1)*.5f,T->h+.5f+.1f*sinf(G.time*5),0);d_cyl(d,0,0,.001f,.12f,0,.5f,5,0xF0604D);d_blob(d,0,-.15f,0,.1f,.1f,0xF0604D,1,6);}}
  else if(q.kind==2){int co=q.i;Coaster*c=&W->co[co];if(!c->ok)return;int r;for(r=0;r<MAXRIDE;r++)if(W->ride[r].used&&W->ride[r].coaster==co+1)break;if(r==MAXRIDE)return;d->dark=cloud;
    for(int t=0;t<c->trains;t++){Train*q2=&c->tr[t];float s=lerpf(q2->ps,q2->s,al);const TS_*k=track_smp(&TK[co],fmodf(s+TK[co].len,TK[co].len));draw_train(d,&TK[co],c->style,s,c->cars,q2->rider,q2->nr,RT[W->ride[r].type].c0,RT[W->ride[r].type].c2,k->dy<-.3f&&q2->v>1.5f);}
    if(W->ride[r].state==RS_BROKEN){d->m=m_move(ride_mat(&W->ride[r]),1.5f,2.1f+.1f*sinf(G.time*5),0);d_cyl(d,0,0,.001f,.12f,0,.5f,5,0xF0604D);d_blob(d,0,-.15f,0,.1f,.1f,0xF0604D,1,6);}}
  else if(q.kind==3){static const u32 C[3]={0x4AA96C,0x35507A,0xE2575B},H[3]={0xF2C14E,0xE77F2E,0x6C5BA7};
    for(int i=0;i<MAXSTAFF;i++){Staff*s=&W->st[i];if(!s->used)continue;float x=lerpf(s->px,s->x,al),z=lerpf(s->pz,s->z,al),y=ground_at(x,z)+.045f;if(!visible(&cam,v3(x,y,z),.6f))continue;bool mv=fabsf(s->x-s->px)+fabsf(s->z-s->pz)>.002f;float hop=s->type==ST_FUN&&s->state==3?.12f*fabsf(sinf(G.time*8)):0;
      draw_blobshadow(d,x,y+.012f,z,.1f);draw_person(d,x,y+hop,z,s->state==1?(int)(G.time*4)&3:s->dir,mv||s->state==1?W->tick*.5f:0,C[s->type],s->type==ST_FUN?0xF6D257:0x3A3F4A,SKIN[s->seed%6],H[s->type],s->type==ST_FUN?9:0,cloud,false,true);
      if(s->type==ST_CLEAN)d_beam(d,v3(.09f,0,.17f),v3(.1f,.34f,.03f),.018f,.018f,0xB57C45);}}
  else if(q.kind==4){int z=q.i;d->dark=cloud;for(int x=0;x<MAPN;x++){Tile*t=&W->t[TIDX(x,z)];if(!t->litter&&!t->mess&&t->scen!=SC_FOUNTAIN)continue;if(!visible(&cam,v3(x+.5f,ground_at(x+.5f,z+.5f),z+.5f),1))continue;
      for(int k=0;k<t->litter;k++){float a=x+.15f+.7f*hashf(x*9+k,z),b=z+.15f+.7f*hashf(x,z*9+k);d->m=m_ry(m_move(m_id(),a,ground_at(a,b)+.045f,b),k*2.f);d_box(d,-.035f,0,-.02f,.035f,.03f,.02f,k&1?0xFFFFFF:k&2?0xE4513B:0xF2C14E);}
      for(int k=0;k<t->mess;k++){float a=x+.3f+.4f*hashf(x*5+k,z+7),b=z+.3f+.4f*hashf(x+7,z*5+k);d->m=m_move(m_id(),a,ground_at(a,b)+.045f,b);d_cyl(d,0,0,.09f,.07f,0,.012f,7,0xA9B84A);}
      if(t->scen==SC_FOUNTAIN){float gy_=ground_at(x+.5f,z+.5f);for(int k=0;k<14;k++){float u=fmodf(G.time*.9f+k/14.f,1),a=k*2.4f;float R=.32f*u,h=.74f+1.1f*u*(1-u)*1.6f-u*.5f;d->m=m_move(m_id(),x+.5f+cosf(a)*R,gy_+h,z+.5f+sinf(a)*R);d_box(d,-.018f,-.018f,-.018f,.018f,.018f,.018f,0xE6FAFF);}}}}
}
static void tile_mark(Draw*d,int x,int z,u32 argb){if(!INMAP(x,z))return;float A=vtxh(x,z),B=vtxh(x+1,z),C=vtxh(x+1,z+1),E=vtxh(x,z+1),h=.06f,w=W->water*STEP-.1f;if(A<w)A=w;if(B<w)B=w;if(C<w)C=w;if(E<w)E=w;V3 a=v3(x+.03f,A+h,z+.03f),b=v3(x+.97f,B+h,z+.03f),c=v3(x+.97f,C+h,z+.97f),e=v3(x+.03f,E+h,z+.97f);d_blend(d,a,c,b,argb);d_blend(d,a,e,c,argb);}
// Ready-made layouts. f/u/U/d/D = slope, 1-4 right turns and 5-8 left turns (tight to grand),
// L/J loop, C/K corkscrew, b block brake, x brake, ^ launch, ! = find the way home.
typedef struct {int style;const char*name,*code;} Design;
static const Design DES[]={
 {0,"Skyhook","fuUUUuf2dDDdfufLf4fuufCf2dfxf!"},
 {0,"Slingshot","f^^^^fLf4fufCf3dfuf3fxf!"},
 {1,"Thunder Ridge","fuUUUUuf2dDDDdfuUUfdDdfuUf4dDdfuufddfuf4dfuffdxf!"},
 {1,"Foxtrot","fuUUUf2dDDdfuuufdddfuf8dfufdxf!"},
 {2,"Garden Run","fuuuuuuf3ddf7dfuf7ddfuffxf!"},
};
typedef struct {int np,w,cost;Piece p[MAXPIECE];} DCache;static DCache DC[COUNT(DES)];
static int design_at(int i,int x,int z,int rot,Piece*out,const char**why);
static Piece next_piece(bool*valid,const char**why);
// Where the first piece after a station placed under the cursor would start.
static Piece station_end(int h){
  static Piece t[MAXPIECE];const char*w;int i=0;while(DES[i].style!=G.toolarg-R_STEEL)i++;design_at(i,G.hx,G.hz,G.rot,t,&w);(void)h;
  Piece p={.type=P_STRAIGHT};s8 s;piece_end(&t[DC[i].w-1],&p.hx,&p.hz,&p.hy,&p.dir,&s);return p;
}
// Legal, but likely to be a mistake.
static const char*place_warn(void){
  if(RT[G.toolarg].kind==RK_STALL){int a,b;rot_off(G.rot,0,-1,&a,&b);a+=G.hx;b+=G.hz;return INMAP(a,b)&&W->t[TIDX(a,b)].kind==K_PATH?0:"No path in front: R turns it";}
  if(RT[G.toolarg].kind==RK_COASTER&&!G.design){Piece p=station_end(0);for(int i=0;i<3;i++){if(piece_blocked(&p,-1))return "Little room ahead: R turns it";s8 s;Piece n={.type=P_STRAIGHT};piece_end(&p,&n.hx,&n.hz,&n.hy,&n.dir,&s);p=n;}}
  return 0;
}
static void draw_ghosts(void){
  Draw D,*d=&D;d_draw(d,&V,0,&cam);u32 ok=0x9078E08A,bad=0xA0F0604D;
  if(G.sel==SEL_RIDE&&G.tool!=T_TRACK){Ride*r=&W->ride[G.selid];if(r->used){s16 x[40],z[40];u8 p[40];int n=ride_tiles(r->type,r->x,r->z,r->rot,x,z,p);for(int i=0;i<n;i++)tile_mark(d,x[i],z[i],0x50F6C945);}}
  if((G.sel==SEL_GUEST&&W->g[G.selid].used&&W->g[G.selid].state!=G_RIDE)||(G.sel==SEL_STAFF&&W->st[G.selid].used)){float x=G.sel==SEL_GUEST?W->g[G.selid].x:W->st[G.selid].x,z=G.sel==SEL_GUEST?W->g[G.selid].z:W->st[G.selid].z,y=ground_at(x,z);d->m=m_move(m_id(),x,y+.62f+.05f*sinf(G.time*4),z);d_cyl(d,0,0,.001f,.09f,0,.16f,4,C_YEL);d->m=m_id();}
  if(G.tool==T_TRACK){
    Ride*r=&W->ride[G.tride];if(!r->used)return;Coaster*c=&W->co[r->coaster-1];
    if(!c->closed){bool v;const char*w;Piece p=next_piece(&v,&w);Track k={0};track_build(&k,&p,1,false);d->tint=v?0xFFFFFF:0xFF3020;d->tintk=.55f;mesh_track(d,&k,c->style,r->col,0);free(k.s);d->tintk=0;
      s16 hx,hz,hy;u8 dr;s8 s;coaster_cursor(c,&hx,&hz,&hy,&dr,&s);float bob=.08f*sinf(G.time*5);d->m=m_ry(m_move(m_id(),hx*.5f,hy*.25f+.62f+bob,hz*.5f),dr*PI/2);d_tri(d,v3(-.16f,0,0),v3(0,0,.38f),v3(.16f,0,0),C_YEL);d_tri(d,v3(-.16f,0,0),v3(.16f,0,0),v3(0,0,.38f),C_YEL);d->m=m_id();
      const Piece*h=&c->p[0];d->m=m_move(m_id(),h->hx*.5f,h->hy*.25f+.62f+bob,h->hz*.5f);d_cyl(d,0,0,.001f,.12f,0,.22f,4,C_GRN);d->m=m_id();}
    if(!G.estok&&TK[r->coaster-1].n){V3 p,t,u;track_at(&TK[r->coaster-1],G.est.fail_s,&p,&t,&u);d->m=m_move(m_id(),p.x,p.y+.45f+.06f*sinf(G.time*6),p.z);d_cyl(d,0,0,.001f,.14f,0,.34f,5,C_COR);d->m=m_id();}
    return;}
  G.warn=0;bool held=G.drag&&(G.tool==T_PATH||G.tool==T_QUEUE);
  if((!G.hover||G.wasover)&&!held)return;
  if(G.tool==T_PATH||G.tool==T_QUEUE){for(int i=0;i<G.np;i++)tile_mark(d,G.px[i],G.pz[i],G.pok?ok:bad);}
  else if(G.tool==T_RIDE){int cost;const char*e=ride_check(G.toolarg,G.hx,G.hz,G.rot,&cost);bool des=RT[G.toolarg].kind==RK_COASTER&&G.design>0;if(!e&&!can_pay(cost+(des?DC[G.design-1].cost:0)))e="Not enough money";if(!e)G.warn=place_warn();s16 x[40],z[40];u8 p[40];int n=ride_tiles(G.toolarg,G.hx,G.hz,G.rot,x,z,p);for(int i=0;i<n;i++)tile_mark(d,x[i],z[i],e?bad:G.warn?0x90F6C945:ok);
    int h=ride_level(n,x,z);const RideType*T=&RT[G.toolarg];Ride r={.x=G.hx,.z=G.hz,.h=h,.rot=G.rot,.type=G.toolarg};M4 m=ride_mat(&r);d->tint=e?0xFF3020:0xFFFFFF;d->tintk=.35f;d->m=m;
    if(T->kind==RK_STALL)mesh_stall(d,G.toolarg,0);else{if(T->kind==RK_COASTER)mesh_station(d,0,T->w,T->c0);else{mesh_flat_static(d,G.toolarg,T->c0,T->c1,T->c2);static Flat gf;flat_init(G.toolarg,&gf,3);draw_flat(d,G.toolarg,&gf,1,T->c0,T->c1,T->c2,0,0);}d->m=m_move(m,T->ent,0,-1);mesh_booth(d,false,T->c1,0xF2EBDD);d->m=m_move(m,T->ext,0,-1);mesh_booth(d,true,T->c1,0xF2EBDD);}
    if(T->kind==RK_COASTER&&G.design>0){static Piece dp[MAXPIECE];static Track gk;static int kx=-1,kz,kr,kd;static const char*kw;int np=0;
      if(kx!=G.hx||kz!=G.hz||kr!=G.rot||kd!=G.design||static_dirty){np=design_at(G.design-1,G.hx,G.hz,G.rot,dp,&kw);track_build(&gk,dp,np,true);kx=G.hx;kz=G.hz;kr=G.rot;kd=G.design;}
      d->m=m_id();if(!e)e=kw;d->tint=e?0xFF3020:0xFFFFFF;d->tintk=.45f;static const u8 CC[3][3]={{0,1,3},{3,4,4},{6,8,2}};mesh_track(d,&gk,DES[G.design-1].style,CC[DES[G.design-1].style],0);cost+=DC[G.design-1].cost;}
    if(T->kind==RK_COASTER&&!des){Piece s=station_end(h);d->tintk=0;d->m=m_ry(m_move(m_id(),s.hx*.5f,s.hy*.25f+.5f+.08f*sinf(G.time*5),s.hz*.5f),s.dir*PI/2);for(int k=0;k<2;k++){V3 a=v3(-.35f,0,.6f),b=v3(.35f,0,.6f),c=v3(0,0,1.4f);d_tri(d,a,k?b:c,k?c:b,C_YEL);}d->m=m_id();}   // the way the train will leave
    G.why=e;G.pcost=cost;}
  else if(G.tool==T_SCEN){bool o=INMAP(G.hx,G.hz)&&!W->t[TIDX(G.hx,G.hz)].kind&&!W->t[TIDX(G.hx,G.hz)].ride&&!tile_wet(G.hx,G.hz);tile_mark(d,G.hx,G.hz,o?ok:bad);if(o){d->m=m_move(m_id(),G.hx+.5f,ground_at(G.hx+.5f,G.hz+.5f),G.hz+.5f);d->tint=0xFFFFFF;d->tintk=.3f;mesh_scenery(d,G.toolarg,G.rot);}}
  else if(G.tool==T_RAISE||G.tool==T_LOWER||G.tool==T_FLAT||G.tool==T_DOZE){int b=G.tool==T_DOZE?1:G.brush;for(int j=0;j<b;j++)for(int i=0;i<b;i++)tile_mark(d,G.hx+i-b/2,G.hz+j-b/2,G.tool==T_DOZE?bad:0x90F6C945);}
  else if(G.tool==T_FURN||G.tool==T_STAFF)tile_mark(d,G.hx,G.hz,INMAP(G.hx,G.hz)&&W->t[TIDX(G.hx,G.hz)].kind==K_PATH?ok:bad);
}
static void rain_overlay(void){
  if(W->wet<.05f||W->weather!=2)return;int n=(int)(fbw*(float)fbh/2600*MINI(1,W->wet));u32 s=1234567;float t=G.time;
  for(int i=0;i<n;i++){float a=(rng_next(&s)&0xFFFF)/65536.f,b=(rng_next(&s)&0xFFFF)/65536.f,v=1.5f+.8f*((rng_next(&s)&255)/255.f);int L=PX(10+6*v);float y=fmodf(b+t*v,1)*(fbh+L)-L,x=fmodf(a+t*.1f*v,1)*fbw;
    for(int j=0;j<L;j++){int Y=(int)y+j,X=(int)(x+j*.18f);if((unsigned)X<(unsigned)fbw&&(unsigned)Y<(unsigned)fbh){u32*p=&fb[(size_t)Y*fbw+X];*p=blend(*p,0xDCEBFA,70);}}}
}

// ---- picking ------------------------------------------------------------
static bool pick_ground(float mx,float my,V3*out){
  float dy=cam.D.y;V3 o=cam_unproj(&cam,mx,my,0);float z0=(14-o.y)/dy,z1=(-.5f-o.y)/dy;
  for(float z=z0;z<z1;z+=.06f){V3 p=vmad(o,cam.D,z);if(p.x<0||p.z<0||p.x>=MAPN||p.z>=MAPN)continue;if(p.y<=MAXI(ground_at(p.x,p.z),W->water*STEP-.12f)){*out=p;return true;}}
  return false;
}
static void pick_thing(void){
  float bd=PX(16);int bk=SEL_NONE,bi=0;
  for(int i=0;i<W->ng;i++){Guest*g=&W->g[i];if(!g->used||g->state==G_RIDE)continue;V3 q=cam_proj(&cam,v3(g->x,ground_at(g->x,g->z)+.22f,g->z));float d=hypotf(q.x-In.mx,q.y-In.my);if(d<bd){bd=d;bk=SEL_GUEST;bi=i;}}
  for(int i=0;i<MAXSTAFF;i++){Staff*g=&W->st[i];if(!g->used)continue;V3 q=cam_proj(&cam,v3(g->x,ground_at(g->x,g->z)+.22f,g->z));float d=hypotf(q.x-In.mx,q.y-In.my)-PX(4);if(d<bd){bd=d;bk=SEL_STAFF;bi=i;}}
  if(bk==SEL_NONE){ // buildings: march the ray against their boxes; coasters: nearest track on screen
    V3 o=cam_unproj(&cam,In.mx,In.my,0);float z0=(16-o.y)/cam.D.y,z1=(0-o.y)/cam.D.y;
    for(float z=z0;z<z1&&bk==SEL_NONE;z+=.1f){V3 p=vmad(o,cam.D,z);int x=(int)floorf(p.x),zz=(int)floorf(p.z);if(!INMAP(x,zz))continue;Tile*t=&W->t[TIDX(x,zz)];if(t->ride&&t->ride!=255){Ride*r=&W->ride[t->ride-1];float h=t->part==PART_BODY?RT[r->type].h:1;if(RT[r->type].kind==RK_COASTER)h=1.2f;if(p.y<r->h*STEP+h){bk=SEL_RIDE;bi=t->ride-1;}}else if(p.y<ground_at(p.x,p.z))break;}
    float td=PX(12);for(int r=0;r<MAXRIDE;r++)if(W->ride[r].used&&W->ride[r].coaster){Track*k=&TK[W->ride[r].coaster-1];for(int i=0;i<k->n;i+=3){V3 q=cam_proj(&cam,k->s[i].p);float d=hypotf(q.x-In.mx,q.y-In.my);if(d<td){td=d;bk=SEL_RIDE;bi=r;}}}
  }
  G.sel=bk;G.selid=bi;G.follow=false;if(bk)sfx(SFX_CLICK,.4f);
}

// ---- tools --------------------------------------------------------------
static void set_tool(int t,int arg){G.tool=t;G.toolarg=arg;G.drag=false;G.np=0;G.why=0;if(t)G.sel=SEL_NONE;}
static void open_builder(int ride){G.tool=T_TRACK;G.tride=ride;G.sel=SEL_NONE;G.tab=TAB_NONE;G.tslope=G.tside=G.tspec=0;G.trad=2;G.tbank=true;
  Coaster*c=&W->co[W->ride[ride].coaster-1];G.tkeep=c->np;s16 hx,hz,hy;u8 dr;s8 s;coaster_cursor(c,&hx,&hz,&hy,&dr,&s);
  V3 p=v3(hx*.5f,hy*.25f,hz*.5f),q=cam_proj(&cam,p);   // keep the end of the track clear of the panel on the right
  if(fbw>0&&camt.scale>0&&(q.x>fbw-PX(400)||q.x<PX(60)||q.y<PX(90)||q.y>fbh-PX(140))){float up=(p.y-2)/tanf(MAXI(camt.pitch,.3f)),sy=sinf(camt.yaw),cy=cosf(camt.yaw);camt.c.x=p.x+cy*PX(170)/camt.scale+sy*up;camt.c.z=p.z-sy*PX(170)/camt.scale+cy*up;G.follow=false;}}
static void est_update(void){Ride*r=&W->ride[G.tride];int co=r->coaster-1;Coaster*c=&W->co[co];G.est=track_run(&TK[co],c->style,c->cars,0);
  if(c->closed){G.est.fail_s=c->fail_s;G.estok=c->failed!=1;return;}   // the finished circuit has had its full test
  phys_loss=1.15f;RunRes m=track_run(&TK[co],c->style,c->cars,0);phys_loss=1;G.est.fail_s=m.fail_s;G.estok=m.ok||TK[co].len<TK[co].station+.2f;}
static Piece next_piece(bool*valid,const char**why){
  Coaster*c=&W->co[W->ride[G.tride].coaster-1];Piece p={0};s8 s;coaster_cursor(c,&p.hx,&p.hz,&p.hy,&p.dir,&s);p.s0=p.s1=s;p.type=P_STRAIGHT;
  if(G.tspec){if(s)p.s1=s+(s>0?-1:1);else{p.type=G.tspec;p.side=G.tside?G.tside:1;}}
  else if(G.tside){int want=clampi(G.tslope,-1,1);if(abs(s)>1)p.s1=s>0?1:-1;else if(s!=want)p.s1=s+(want>s?1:-1);else{   // reach the chosen slope first: turns can't change it
    p.type=P_TURN;p.side=G.tside;p.rad=G.trad;p.flags=G.tbank?PF_BANK:0;}}
  else if(G.tslope!=s)p.s1=s+(G.tslope>s?1:-1);
  *why=piece_blocked(&p,W->ride[G.tride].coaster-1);if(!piece_allowed(&p,c->style))*why="This coaster cannot do that";
  if(c->np>=MAXPIECE-1)*why="This coaster is long enough";
  *valid=!*why;return p;
}
static bool climbs(const Piece*p){return (p->type==P_STRAIGHT||p->type==P_TURN)&&(p->s0>0||p->s1>0);}
// Give climbs a lift chain wherever an empty train would arrive too slowly, crest included.
static void chain_auto(int co,int from){
  Coaster*c=&W->co[co];for(int i=from;i<c->np;i++){Piece*p=&c->p[i];if(!climbs(p)||(p->flags&PF_CHAIN))continue;
    track_build(&TK[co],c->p,i+1,false);phys_loss=1.15f;RunRes q=track_run(&TK[co],c->style,c->cars,0);phys_loss=1;if(!q.ok||q.vend<1.5f)p->flags|=PF_CHAIN;}
}
static bool track_add(int ride,Piece p,bool charge){
  Ride*r=&W->ride[ride];int co=r->coaster-1;Coaster*c=&W->co[co];c->p[c->np++]=p;
  chain_auto(co,c->np-1);int cost=piece_cost(&c->p[c->np-1],c->style);   // priced with its lift chain, exactly as a refund is
  if(charge&&!can_pay(cost)){c->np--;track_build(&TK[co],c->p,c->np,false);toast(0,"Not enough money: that piece costs %s",money(cost));sfx(SFX_BAD,.5f);return false;}
  if(charge){pay(cost,L_BUILD);r->spent+=cost;}
  return true;
}
static void track_build_now(void){
  bool v;const char*w;Ride*r=&W->ride[G.tride];Coaster*c=&W->co[r->coaster-1];if(c->closed)return;Piece p=next_piece(&v,&w);
  if(!v){toast(0,"%s",w);sfx(SFX_BAD,.5f);return;}
  if(!track_add(G.tride,p,true))return;
  coaster_changed(G.tride);est_update();sfx(SFX_BUILD,.5f);if(p.type==G.tspec)G.tspec=0;
  if(c->closed){sfx(SFX_FAN,.7f);if(c->ok)toast(1,"Circuit complete! Thrill %.1f, force %.1f",r->thrill,r->force);else toast(0,c->failed==2?"Circuit complete, but it needs brakes before the station":"Circuit complete, but the train stalls at the red marker");}
}
static void track_undo(void){
  Ride*r=&W->ride[G.tride];Coaster*c=&W->co[r->coaster-1];if(c->np<=RT[r->type].w)return;if(r->state!=RS_CLOSED)ride_close(G.tride);
  int full=piece_cost(&c->p[c->np-1],c->style);bool old=r->riders>0&&c->np<=G.tkeep;earn(old?full/2:full,L_BUILD);r->spent-=full;c->np--;G.tkeep=MINI(G.tkeep,c->np);   // used track sells for half, like the rest of the ride
  coaster_changed(G.tride);est_update();sfx(SFX_CRUNCH,.4f);
}
static void track_finish(void){
  Ride*r=&W->ride[G.tride];Coaster*c=&W->co[r->coaster-1];int from=c->np;int n=auto_finish(r->coaster-1);
  if(!n){toast(0,"No clear route back to the station from here");sfx(SFX_BAD,.5f);return;}
  chain_auto(r->coaster-1,from);s64 cost=0;for(int i=from;i<c->np;i++)cost+=piece_cost(&c->p[i],c->style);
  if(!can_pay(cost)){c->np=from;coaster_changed(G.tride);toast(0,"Finishing it would cost %s",money(cost));sfx(SFX_BAD,.5f);return;}
  pay(cost,L_BUILD);r->spent+=cost;coaster_changed(G.tride);est_update();sfx(SFX_FAN,.7f);
  if(c->ok)toast(1,"Finished with %d pieces for %s",n,money(cost));else toast(0,c->failed==2?"Finished, but it needs brakes before the station":"Finished, but the train stalls at the red marker");
}
static int design_apply(int ride,const char*code){ // returns cost, or -1 with nothing changed but the station
  Ride*r=&W->ride[ride];int co=r->coaster-1;Coaster*c=&W->co[co];int from=c->np;
  for(const char*q=code;*q;q++){
    if(*q=='!'){track_build(&TK[co],c->p,c->np,false);if(!auto_finish(co))goto fail;break;}
    int want=*q=='f'?0:*q=='u'?1:*q=='U'?2:*q=='d'?-1:*q=='D'?-2:9;
    for(int guard=0;guard<6;guard++){
      Piece p={0};s8 s;coaster_cursor(c,&p.hx,&p.hz,&p.hy,&p.dir,&s);p.type=P_STRAIGHT;p.s0=p.s1=s;bool done=true;
      if(want!=9){if(want!=s){p.s1=s+(want>s?1:-1);done=p.s1==want;}}
      else if(s!=0&&!(*q>='1'&&*q<='8'&&abs(s)==1)){p.s1=s+(s>0?-1:1);done=false;}
      else if(*q>='1'&&*q<='8'){int k=*q-'1';p.type=P_TURN;p.side=k<4?1:-1;p.rad=k%4;p.flags=PF_BANK;}
      else switch(*q){case 'L':p.type=P_LOOP;p.side=1;break;case 'J':p.type=P_LOOP;p.side=-1;break;case 'C':p.type=P_CORK;p.side=1;break;case 'K':p.type=P_CORK;p.side=-1;break;case 'b':p.type=P_BLOCK;break;case 'x':p.type=P_BRAKE;break;case '^':p.type=P_BOOST;break;}
      if(c->np>=MAXPIECE-2||!piece_allowed(&p,c->style)||piece_blocked(&p,co))goto fail;
      occ_add(co,c->np,&p);track_add(ride,p,false);if(done)break;}
  }
  chain_auto(co,from);
  int cost=0;for(int i=from;i<c->np;i++)cost+=piece_cost(&c->p[i],c->style);return cost;
fail:c->np=from;occ_rebuild();return -1;
}
// Each ready-made layout is worked out once on an empty field, then stamped down wherever it is placed.
static void designs_init(void){
  World*real=W;W=calloc(1,sizeof(World));
  for(int i=0;i<COUNT(DES);i++){
    static const int SP[6][2]={{36,40},{20,48},{50,48},{30,30},{30,64},{60,60}};
    for(int k=0;k<6&&!DC[i].np;k++)for(int rot=0;rot<4&&!DC[i].np;rot++){
      memset(W,0,sizeof(World));memset(W->vh,4,sizeof W->vh);W->water=-4;W->sandbox=1;W->unlocked=-1;occ_rebuild();
      int id=ride_place(R_STEEL+DES[i].style,SP[k][0],SP[k][1],rot);if(id<0)continue;int cost=design_apply(id,DES[i].code);if(cost<0)continue;
      Coaster*c=&W->co[W->ride[id].coaster-1];DC[i].np=c->np;DC[i].w=RT[W->ride[id].type].w;DC[i].cost=cost;
      for(int j=0;j<c->np;j++){Piece p=c->p[j];int a,b;rot_off(4-rot,p.hx-2*SP[k][0]-1,p.hz-2*SP[k][1]-1,&a,&b);p.hx=a;p.hz=b;p.hy-=9;p.dir=(p.dir+4-rot)&3;DC[i].p[j]=p;}}}
  free(W);W=real;TK[0].n=0;
}
static int design_at(int i,int x,int z,int rot,Piece*out,const char**why){ // returns piece count; why = first problem, or 0
  const DCache*c=&DC[i];s16 tx[40],tz[40];u8 pt[40];int n=ride_tiles(R_STEEL+DES[i].style,x,z,rot,tx,tz,pt),h=ride_level(n,tx,tz);*why=0;
  for(int j=0;j<c->np;j++){Piece p=c->p[j];int a,b;rot_off(rot,p.hx,p.hz,&a,&b);p.hx=a+2*x+1;p.hz=b+2*z+1;p.hy+=h*2+1;p.dir=(p.dir+rot)&3;out[j]=p;if(j>=c->w&&!*why)*why=piece_blocked(&p,-1);}
  return c->np;
}
static void path_plan(void){ // L-shaped stroke from the drag start to the cursor
  G.np=0;G.pok=true;G.pcost=0;G.why=0;int x=G.drag?G.dx:G.hx,z=G.drag?G.dz:G.hz,k=G.tool==T_QUEUE?K_QUEUE:K_PATH;bool xf=abs(G.hx-x)>=abs(G.hz-z);
  for(int leg=0;leg<2;leg++){bool ax=(leg==0)==xf;while(ax?x!=G.hx:z!=G.hz){if(G.np<199){G.px[G.np]=x;G.pz[G.np++]=z;}if(ax)x+=G.hx>x?1:-1;else z+=G.hz>z?1:-1;}}
  if(G.np<200){G.px[G.np]=x;G.pz[G.np++]=z;}
  for(int i=0;i<G.np;i++){const char*e=path_check(G.px[i],G.pz[i]);if(e){G.pok=false;G.why=e;}else G.pcost+=path_price(G.px[i],G.pz[i],k);}
  if(k==K_QUEUE){ // a queue stops at the edge of a path: guests cannot walk along a queue, so replacing path would cut the park in two
    int a=0,b,n=0;while(a<G.np&&W->t[TIDX(clampi(G.px[a],0,MAPN-1),clampi(G.pz[a],0,MAPN-1))].kind==K_PATH)a++;
    for(b=a;b<G.np&&W->t[TIDX(clampi(G.px[b],0,MAPN-1),clampi(G.pz[b],0,MAPN-1))].kind!=K_PATH;b++){G.px[n]=G.px[b];G.pz[n++]=G.pz[b];}
    if(!n){G.np=MINI(G.np,1);G.pok=false;G.why="That is already a path. A queue ends beside it";return;}
    G.np=n;G.pok=true;G.why=0;G.pcost=0;for(int i=0;i<n;i++){const char*e=path_check(G.px[i],G.pz[i]);if(e){G.pok=false;G.why=e;}else G.pcost+=path_price(G.px[i],G.pz[i],k);}}
  if(!can_pay(G.pcost)){G.pok=false;G.why="Not enough money";}
}
static void path_commit(void){
  G.drag=false;if(G.pok){path_stroke(G.px,G.pz,G.np,G.tool==T_QUEUE?K_QUEUE:K_PATH);if(G.pcost)pay(G.pcost,L_LAND);sfx(SFX_BUILD,.5f);}else{toast(0,"%s",G.why?G.why:"Can't build that");sfx(SFX_BAD,.5f);}G.np=0;
}
static int lastx=-1,lastz=-1;   // tile the held button last acted on
static void tool_use(void){
  int x=G.hx,z=G.hz;
  if(G.tool==T_PATH||G.tool==T_QUEUE){
    if(In.press[0]){G.drag=true;G.dx=x;G.dz=z;}
    path_plan();
    if(In.rel[0]&&G.drag)path_commit();
    return;}
  bool fresh=In.press[0]||(In.down[0]&&(x!=lastx||z!=lastz)&&lastx>=0);if(!fresh)return;bool first=In.press[0];lastx=x;lastz=z;
  switch(G.tool){
  case T_RIDE:if(!first)return;{int cost;const char*e=ride_check(G.toolarg,x,z,G.rot,&cost);static Piece dp[MAXPIECE];int dn=0;if(G.design>0&&RT[G.toolarg].kind==RK_COASTER){const char*w;dn=design_at(G.design-1,x,z,G.rot,dp,&w);if(!e)e=w;}
      if(!e&&!can_pay(cost+(dn?DC[G.design-1].cost:0)))e="Not enough money";if(!e){int n=0;for(int i=0;i<MAXRIDE;i++)n+=W->ride[i].used;if(n==MAXRIDE)e="The park is full: 64 rides and stalls";}if(e){toast(0,"%s",e);sfx(SFX_BAD,.5f);return;}
      int id=ride_place(G.toolarg,x,z,G.rot);if(id<0){toast(0,"No room for another one");return;}sfx(SFX_BUILD,.8f);
      if(RT[G.toolarg].kind==RK_STALL&&place_warn())toast(0,"No path in front of it yet, so guests can't use it");
      if(RT[G.toolarg].kind==RK_COASTER){int des=G.design;set_tool(T_NONE,0);
        if(des>0){Coaster*k=&W->co[W->ride[id].coaster-1];memcpy(k->p,dp,sizeof(Piece)*dn);k->np=dn;pay(DC[des-1].cost,L_BUILD);W->ride[id].spent+=DC[des-1].cost;snprintf(W->ride[id].name,28,"%s",DES[des-1].name);coaster_changed(id);
          G.sel=SEL_RIDE;G.selid=id;G.tab=TAB_NONE;toast(k->ok,k->ok?"%s built. Connect the queue and open it":"%s built, but it stalls here",DES[des-1].name);}
        else{open_builder(id);est_update();}}
      else if(RT[G.toolarg].kind==RK_FLAT){set_tool(T_NONE,0);G.sel=SEL_RIDE;G.selid=id;G.tab=TAB_NONE;toast(1,"Join the blue queue and the exit to your paths, then open it");}
      return;}
  case T_SCEN:{if(!INMAP(x,z))return;Tile*t=&W->t[TIDX(x,z)];if(t->kind||t->ride||tile_wet(x,z)||(t->scen==G.toolarg&&!first))return;if(track_low_over(x,z)<tile_top(x,z)+SCEN[G.toolarg].h){toast(0,"Coaster track is too low here");return;}if(!can_pay(SCEN[G.toolarg].cost)){toast(0,"Not enough money");return;}t->scen=G.toolarg;t->var=(u8)(G.rot+hash2(x,z)%4*4);mark(x,z);pay(SCEN[G.toolarg].cost,L_LAND);sfx(SFX_BUILD,.35f);return;}
  case T_FURN:{if(!INMAP(x,z)||W->t[TIDX(x,z)].kind!=K_PATH){if(first)toast(0,"That goes on a path");return;}Tile*t=&W->t[TIDX(x,z)];if(t->furn==G.toolarg||!can_pay(FURN[G.toolarg].cost))return;t->furn=G.toolarg;mark(x,z);pay(FURN[G.toolarg].cost,L_LAND);sfx(SFX_BUILD,.35f);return;}
  case T_RAISE:case T_LOWER:case T_FLAT:{int b=G.brush,x0=clampi(x-b/2,0,MAPN-1),z0=clampi(z-b/2,0,MAPN-1),x1=clampi(x-b/2+b,1,MAPN),z1=clampi(z-b/2+b,1,MAPN);static int fl;int lo=99,hi=-9;for(int j=z0;j<=z1;j++)for(int i=x0;i<=x1;i++){lo=MINI(lo,W->vh[j][i]);hi=MAXI(hi,W->vh[j][i]);}
      if(first)fl=(int)lrintf(ground_at(G.hpos.x,G.hpos.z)/STEP);
      if(!first&&G.tool!=T_FLAT)return;
      int h=G.tool==T_RAISE?(lo==hi?hi+1:hi):G.tool==T_LOWER?(lo==hi?lo-1:lo):fl,cost;const char*e=land_set(x0,z0,x1,z1,h,false,&cost,true);if(!e&&!can_pay(cost))e="Not enough money";if(e){toast(0,"%s",e);sfx(SFX_BAD,.4f);return;}land_set(x0,z0,x1,z1,h,true,&cost,true);if(cost)pay(cost,L_LAND);path_dirty=rides_dirty=true;sfx(SFX_CRUNCH,.4f);return;}
  case T_DOZE:{if(!INMAP(x,z))return;Tile*t=&W->t[TIDX(x,z)];if(t->ride&&t->ride!=255){if(first){G.confirm=t->ride;}return;}if(t->kind){if(t->furn){t->furn=0;mark(x,z);}else path_put(x,z,K_NONE);sfx(SFX_CRUNCH,.4f);}else if(t->scen){pay(300,L_LAND);t->scen=0;mark(x,z);sfx(SFX_CRUNCH,.4f);}return;}
  case T_STAFF:if(!first)return;if(!INMAP(x,z)||W->t[TIDX(x,z)].kind!=K_PATH){toast(0,"Staff start on a path");return;}if(staff_hire(G.toolarg,x,z)>=0){sfx(SFX_BELL,.5f);toast(1,"%s hired",STAFFN[G.toolarg]);}return;
  }
}
static void game_load_done(void);
#include "ui.c"

static void game_load_done(void){G.own=false;G.month0=W->month;G.mark0=park_mark();G.savebad=false;G.askstart=0;cam_init=false;G.title=false;G.menu=false;G.sel=0;G.confirm=0;G.follow=G.drag=G.hover=false;set_tool(0,0);G.tab=0;lsun=-1;}
static void camera_input(float dt){
  if(!cam_init){cam_init=true;memset(&camt,0,sizeof camt);camt.c=v3(W->gatex+.5f,2,9);camt.yaw=.7f;camt.pitch=.60f;camt.scale=48*UI;cam=camt;}
  if(!G.title&&!G.menu){
    float sp=14*dt*(48*UI)/camt.scale*(In.key[KEY_SHIFT]?2.2f:1),x=0,z=0;bool ctrl=In.key[KEY_CTRL];
    if(!ctrl&&In.key['A'])x-=1;
    if(!ctrl&&In.key['D'])x+=1;
    if(!ctrl&&In.key['W'])z+=1;
    if(!ctrl&&In.key['S'])z-=1;
    if(G.tool!=T_TRACK){if(In.key[KEY_LEFT])x-=1;if(In.key[KEY_RIGHT])x+=1;if(In.key[KEY_UP])z+=1;if(In.key[KEY_DOWN])z-=1;}
    if(x||z){G.follow=false;V3 f=v3(sinf(camt.yaw),0,cosf(camt.yaw)),r=v3(f.z,0,-f.x);camt.c=vadd(camt.c,vadd(vmul(r,x*sp),vmul(f,z*sp*1.3f)));}
    if(hit_key('Q'))camt.yaw+=PI/4;
    if(hit_key('E'))camt.yaw-=PI/4;
    if((In.down[1]||In.down[2])&&!In.press[1]&&!In.press[2]){float dx=In.mx-In.pmx,dy=In.my-In.pmy;
      if(In.down[2]){camt.yaw+=dx*.006f;cam.yaw=camt.yaw;}
      else{G.follow=false;V3 f=v3(sinf(camt.yaw),0,cosf(camt.yaw)),r=v3(f.z,0,-f.x);V3 m=vadd(vmul(r,-dx/camt.scale),vmul(f,dy/(camt.scale*sinf(camt.pitch))));camt.c=vadd(camt.c,m);cam.c=vadd(cam.c,m);}}
    if(In.wheel&&!G.wasover){float o=camt.scale,n=clampf(o*powf(1.18f,In.wheel),9*UI,190*UI);V3 b;if(pick_ground(In.mx,In.my,&b)&&!G.follow){float t=1-o/n;camt.c=v3(lerpf(camt.c.x,b.x,t),camt.c.y,lerpf(camt.c.z,b.z,t));}camt.scale=n;}
  }else if(G.title)camt.yaw+=dt*.05f;
  if(G.follow){float x=0,z=0;bool ok=false;if(G.sel==SEL_GUEST&&W->g[G.selid].used){x=W->g[G.selid].x;z=W->g[G.selid].z;ok=true;}if(G.sel==SEL_STAFF&&W->st[G.selid].used){x=W->st[G.selid].x;z=W->st[G.selid].z;ok=true;}if(ok){camt.c.x=x;camt.c.z=z;}else G.follow=false;}
  camt.c.x=clampf(camt.c.x,0,MAPN);camt.c.z=clampf(camt.c.z,0,MAPN);camt.c.y=2;
  float k=1-expf(-dt*14);cam.c=vlerp(cam.c,camt.c,k);cam.yaw=lerpf(cam.yaw,camt.yaw,k);cam.scale=lerpf(cam.scale,camt.scale,k);cam.pitch=camt.pitch;
  if(vlen(vsub(cam.c,camt.c))*cam.scale<.4f)cam.c=camt.c;
  if(fabsf(cam.yaw-camt.yaw)<.0006f)cam.yaw=camt.yaw;
  if(fabsf(cam.scale-camt.scale)<cam.scale*.0008f)cam.scale=camt.scale;
}
static void game_init(void){light_init();loop_init();flat_rate_all();designs_init();world_new(0);shadow_setup(MAPN*.5f,8);G.brush=1;G.trad=2;G.tbank=true;}
static u32*game_frame(int w,int h,float dt){
  double t0=plat_time(),t1;dt=clampf(dt,0,.1f);G.time+=dt;
  float s=MINI(h/960.f,w/1500.f);UI=h<700?.8f:h<772?.9f:s<1.12f?1:s<1.4f?1.25f:s<1.8f?1.5f:s<2.6f?2:2.5f;
  view_resize(&V,w,h);G.wasover=covered();covk^=1;ncov[covk]=0;G.uiover=G.uihot=false;
  camera_input(dt);cam.w=w;cam.h=h;cam_update(&cam);
  if(!G.title&&!G.menu){
    if(hit_key(KEY_SPACE))G.speed=G.speed?0:1;
    for(int i=0;i<4;i++)if(hit_key('1'+i))G.speed=1<<i;
    if(hit_key(KEY_F3))G.perf=!G.perf;
    if(hit_key(KEY_F5)){if(world_save("quick"))toast(1,"Saved");else toast(0,"Could not write the save file");}
    if(hit_key(KEY_F9)){autosave();if(world_load("quick")){game_load_done();toast(1,"Loaded");}else toast(0,save_exists("quick")?"The quick save is damaged or from another version":"No quick save yet");}
    if(hit_key('R'))G.rot=(G.rot+1)&3;
    if(hit_key(KEY_ESC)){if(G.confirm)G.confirm=0;else if(G.tool==T_TRACK&&G.tab)G.tab=0;else if(G.tool)set_tool(0,0);else if(G.sel)G.sel=0;else if(G.tab)G.tab=0;else G.menu=true;In.nk=0;}
    V3 p;G.hover=!G.wasover&&pick_ground(In.mx,In.my,&p);if(G.hover){G.hx=(int)p.x;G.hz=(int)p.z;G.hpos=p;}
    static float rx,ry;if(In.press[1]){rx=In.mx;ry=In.my;}
    if(In.rel[1]&&!G.wasover&&hypotf(In.mx-rx,In.my-ry)<PX(5)&&G.tool&&G.tool!=T_TRACK)set_tool(0,0);
    if(G.confirm)G.hover=false;
    if(!In.down[0]||G.confirm||G.menu)lastx=-1;
    if(G.hover){if(G.tool&&G.tool!=T_TRACK)tool_use();else if(G.tool==T_NONE&&In.press[0])pick_thing();In.press[0]=false;}   // a click on the world must not also press a panel it opens
    if(G.drag&&In.rel[0]&&!G.hover&&G.np)path_commit();   // let go over a panel: build what was shown
    if(!In.down[0])G.drag=false;
  }
  // simulation: fixed steps, more of them at higher speed, with a time cap so it can never spiral
  int sp=G.title?1:G.menu?0:G.speed;G.acc+=dt*sp;double cap=plat_time()+.012;int nt=0;
  while(G.acc>=TICK){sim_tick();G.acc-=TICK;nt++;if(plat_time()>cap){G.acc=MINI(G.acc,TICK);break;}}
  G.alpha=sp?clampf(G.acc/TICK,0,1):1;paths_update();
  if(autosave_due){autosave_due=false;if(!autosave())toast(0,"Autosave failed. Is the disk full?");}
  t1=plat_time();G.ms[0]=(float)(t1-t0)*1000;t0=t1;
  view_frame(&V,&cam);static Cam last;float q=roundf(W->sun*24)/24;bool turned=last.yaw!=cam.yaw||last.scale!=cam.scale||last.pitch!=cam.pitch;last=cam;
  if(turned||q!=lsun){V.gen++;g_sun=q;lsun=q;}
  static const u32 B0[3]={0x9FD3E8,0x8FD6E6,0xF2C99B},B1[3]={0x4F93B8,0x3F9FBF,0xC9794F};V.bg0=col_mul(B0[W->biome],.7f+.3f*q);V.bg1=col_mul(B1[W->biome],.7f+.3f*q);
  V.bgy0=1e9f;V.bgy1=-1e9f;for(int i=0;i<4;i++){float y=cam_proj(&cam,v3(i&1?MAPN:0,0,i&2?MAPN:0)).y+cam.oy;V.bgy0=MINI(V.bgy0,y);V.bgy1=MAXI(V.bgy1,y);}
  if(static_dirty){static_dirty=false;scene_rebuild();}
  view_static(&V,&cam,mlist,nmlist);
  t1=plat_time();G.ms[1]=(float)(t1-t0)*1000;t0=t1;
  view_begin(&V);ndyn=0;
  for(int i=0;i<W->ng;i+=GB)dynq[ndyn++]=(DynItem){0,i};
  for(int i=0;i<MAXRIDE;i++)if(W->ride[i].used)dynq[ndyn++]=(DynItem){1,i};
  for(int i=0;i<MAXCOAST;i++)if(W->co[i].used)dynq[ndyn++]=(DynItem){2,i};
  dynq[ndyn++]=(DynItem){3,0};for(int z=0;z<MAPN;z++)dynq[ndyn++]=(DynItem){4,z};
  jobs_run(dyn_job,0,ndyn);if(!G.title)draw_ghosts();
  t1=plat_time();G.ms[2]=(float)(t1-t0)*1000;t0=t1;
  view_compose(&V);fb=V.out;fbw=w;fbh=h;clip_all();
  t1=plat_time();G.ms[3]=(float)(t1-t0)*1000;t0=t1;
  rain_overlay();tip=0;ui_frame(dt);if(tip){const Font*f=font_get(0,14);int tw=text_w(f,tip)+PX(16),tx=MINI((int)In.mx+PX(14),w-tw),ty=(int)In.my+PX(18);round_rect(tx,ty,tw,PX(26),PX(6),C_BG,240);text(f,tx+PX(8),ty+PX(4),tip,C_TXT);}
  t1=plat_time();G.ms[4]=(float)(t1-t0)*1000;G.fms[G.fi++%240]=dt*1000;
  memset(In.press,0,sizeof In.press);memset(In.rel,0,sizeof In.rel);In.wheel=0;In.nk=0;In.pmx=In.mx;In.pmy=In.my;
  return V.out;
}
