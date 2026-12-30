// Test harness: runs the game without a window, drives it with a script, writes screenshots.
#include "render.c"
#include "phys.c"
#include "track.c"
#include "mesh.c"
#include "sim.c"
#include "audio.c"
#include "game.c"
#include <time.h>
#include <unistd.h>
double plat_time(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static char hdir[400]="./";const char*plat_save_dir(void){return hdir;}
bool plat_atomic_write(const char*p,const void*d,size_t n){char t[500];snprintf(t,500,"%s.tmp",p);FILE*f=fopen(t,"wb");if(!f)return false;bool ok=fwrite(d,1,n,f)==n;ok&=fclose(f)==0;if(ok)remove(p);return ok&&rename(t,p)==0;}
void plat_quit(void){}void plat_toggle_fullscreen(void){}
static int SW=1600,SH=900;
static void shot(const char*n){u32*o=V.out;FILE*f=fopen(n,"wb");fprintf(f,"P6\n%d %d\n255\n",V.w,V.h);for(int i=0;i<V.w*V.h;i++){u8 c[3]={o[i]>>16,o[i]>>8,o[i]};fwrite(c,1,3,f);}fclose(f);}
static void frame(float dt){game_frame(SW,SH,dt);}
static void settle(void){for(int i=0;i<90;i++)frame(1/60.f);}
#include "script.h"
int main(int c,char**v){jobs_init(c>2?atoi(v[2]):4);game_init();return script(c>1?v[1]:"title");}
