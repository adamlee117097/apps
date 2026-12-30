// Loop & Ledger - shared types, maths and small helpers.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>
#include <stdarg.h>
#include <pthread.h>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;

#define PI 3.14159265358979f
#define MINI(a,b) ((a)<(b)?(a):(b))
#define MAXI(a,b) ((a)>(b)?(a):(b))
#define COUNT(a) ((int)(sizeof(a)/sizeof((a)[0])))
static inline float clampf(float v,float a,float b){return v<a?a:v>b?b:v;}
static inline int clampi(int v,int a,int b){return v<a?a:v>b?b:v;}
static inline float lerpf(float a,float b,float t){return a+(b-a)*t;}
static inline float smooth01(float t){t=clampf(t,0,1);return t*t*(3-2*t);}

typedef struct {float x,y,z;} V3;
static inline V3 v3(float x,float y,float z){V3 r={x,y,z};return r;}
static inline V3 vadd(V3 a,V3 b){return v3(a.x+b.x,a.y+b.y,a.z+b.z);}
static inline V3 vsub(V3 a,V3 b){return v3(a.x-b.x,a.y-b.y,a.z-b.z);}
static inline V3 vmul(V3 a,float s){return v3(a.x*s,a.y*s,a.z*s);}
static inline V3 vmad(V3 a,V3 b,float s){return v3(a.x+b.x*s,a.y+b.y*s,a.z+b.z*s);}
static inline float vdot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline V3 vcross(V3 a,V3 b){return v3(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static inline float vlen(V3 a){return sqrtf(vdot(a,a));}
static inline V3 vnorm(V3 a){float l=vlen(a);return l>1e-9f?vmul(a,1/l):v3(0,1,0);}
static inline V3 vlerp(V3 a,V3 b,float t){return v3(lerpf(a.x,b.x,t),lerpf(a.y,b.y,t),lerpf(a.z,b.z,t));}

// Affine transform: columns are the local x, y, z axes plus an origin.
typedef struct {V3 x,y,z,o;} M4;
static inline M4 m_id(void){M4 m={{1,0,0},{0,1,0},{0,0,1},{0,0,0}};return m;}
static inline V3 m_dir(const M4*m,V3 p){return vadd(vadd(vmul(m->x,p.x),vmul(m->y,p.y)),vmul(m->z,p.z));}
static inline V3 m_pt(const M4*m,V3 p){return vadd(m_dir(m,p),m->o);}
static inline M4 m_mul(M4 a,M4 b){M4 r;r.x=m_dir(&a,b.x);r.y=m_dir(&a,b.y);r.z=m_dir(&a,b.z);r.o=m_pt(&a,b.o);return r;}
static inline M4 m_move(M4 m,float x,float y,float z){m.o=m_pt(&m,v3(x,y,z));return m;}
static inline M4 m_ry(M4 m,float a){float c=cosf(a),s=sinf(a);M4 r={{c,0,-s},{0,1,0},{s,0,c},{0,0,0}};return m_mul(m,r);}
static inline M4 m_rx(M4 m,float a){float c=cosf(a),s=sinf(a);M4 r={{1,0,0},{0,c,s},{0,-s,c},{0,0,0}};return m_mul(m,r);}
static inline M4 m_rz(M4 m,float a){float c=cosf(a),s=sinf(a);M4 r={{c,s,0},{-s,c,0},{0,0,1},{0,0,0}};return m_mul(m,r);}
static inline M4 m_scale(M4 m,float s){m.x=vmul(m.x,s);m.y=vmul(m.y,s);m.z=vmul(m.z,s);return m;}

static inline u32 rng_next(u32*s){u32 x=*s;x^=x<<13;x^=x>>17;x^=x<<5;*s=x?x:0x9E3779B9u;return *s;}
static inline u32 hash2(int x,int y){u32 h=(u32)x*374761393u+(u32)y*668265263u;h=(h^(h>>13))*1274126177u;return h^(h>>16);}
static inline float hashf(int x,int y){return (hash2(x,y)&0xFFFF)/65535.0f;}

#define RGB(r,g,b) ((u32)(((r)<<16)|((g)<<8)|(b)))
static inline u32 col_mul(u32 c,float f){
  int r=(int)(((c>>16)&255)*f),g=(int)(((c>>8)&255)*f),b=(int)((c&255)*f);
  return RGB(clampi(r,0,255),clampi(g,0,255),clampi(b,0,255));}
static inline u32 col_mix(u32 a,u32 b,float t){
  int r=(int)lerpf((a>>16)&255,(b>>16)&255,t),g=(int)lerpf((a>>8)&255,(b>>8)&255,t),bb=(int)lerpf(a&255,b&255,t);
  return RGB(r,g,bb);}

double plat_time(void);                 // seconds, monotonic
const char* plat_save_dir(void);        // folder for saves, with trailing separator
bool plat_atomic_write(const char*path,const void*data,size_t n);
void plat_quit(void);
void plat_toggle_fullscreen(void);

// ---- worker pool --------------------------------------------------------
typedef void (*JobFn)(void*ctx,int item,int worker);
#define MAX_WORKERS 16
void jobs_init(int threads);
void jobs_run(JobFn fn,void*ctx,int items);
extern int g_workers;
