// World state. Everything in World is plain data with indices, never pointers,
// so saving is a single checked block write.
#pragma once
#include "base.h"
#define MAPN 96
#define MAXRIDE 64
#define MAXCOAST 16
#define MAXPIECE 360
#define MAXGUEST 6000
#define MAXSTAFF 80
#define MAXTRAIN 4
#define MAXRIDERS 64
#define QUEMAX 160
#define TIDX(x,z) ((z)*MAPN+(x))
#define INMAP(x,z) ((unsigned)(x)<MAPN&&(unsigned)(z)<MAPN)
#define STEP 0.5f                    // height of one terrain step, in tiles
#define TICK (1.0f/32)               // simulation step in seconds
static const int DX[4]={0,1,0,-1},DZ[4]={1,0,-1,0};

enum{K_NONE,K_PATH,K_QUEUE};
enum{PART_BODY,PART_ENT,PART_EXIT,PART_GATE};
typedef struct {u8 kind,scen,var,furn,litter,mess,ride,part;} Tile;   // 8 bytes

enum{P_STATION,P_STRAIGHT,P_TURN,P_LOOP,P_CORK,P_BRAKE,P_BLOCK,P_BOOST};
enum{PF_CHAIN=1,PF_BANK=2};
typedef struct {u8 type;s8 s0,s1,side;u8 rad,flags,dir,pad;s16 hx,hz,hy,pad2;} Piece;

typedef struct {float s,ps,v;u8 state,nr;s16 timer;s16 rider[24];} Train;
enum{TR_LOAD,TR_RUN,TR_UNLOAD};
typedef struct {
  u8 used,style,cars,trains,closed,ok,failed,deadblocks;int np;   // failed: 1 stalls, 2 too fast into the station; deadblocks: block brakes that cannot work
  Piece p[MAXPIECE];Train tr[MAXTRAIN];
  float vmax,gmax,gmin,lat,air,drop,len,time;int drops,inv;float fail_s;
} Coaster;

enum{RS_CLOSED,RS_OPEN,RS_BROKEN};
typedef struct {
  u8 used,type,rot,state;s16 x,z;u8 h,coaster,col[3],broken;   // h: terrain step the ride stands on; coaster: index+1; broken: still needs a mechanic, even while closed
  s16 ex,ez,xx,xz;                                         // entrance and exit booth tiles
  int price;float thrill,force,queasy,value;
  int built,upkeep,reliab;float wear;
  u8 run,nr;s16 timer;s16 rider[MAXRIDERS];
  s16 q[QUEMAX];int nq;
  s64 income,spent;int riders,mriders,lmriders;float sat;int mech;int breaks;char name[28];
} Ride;

enum{G_WALK,G_ENTER,G_QUEUE,G_RIDE,G_SHOP,G_SIT,G_LEAVE};
typedef struct {
  float x,z,px,pz;                    // 16 bytes: touched every tick
  float dx,dz;s16 tx,tz;s16 dest;u8 state,dir;
  float speed;s16 timer;s16 ride;
  float happy,hunger,thirst,bladder,energy,queasy;
  int cash,spent;float qpos;s8 lane;u8 shirt,pants,skin,hair,item,litter,thought;s16 tride;s16 ttime;
  float pref;u32 seed;u64 rode;s16 rides,lost;u8 used,hat,stray,pad;   // rode: one bit per ride slot; stray: steps walked along a queue going nowhere
} Guest;

// Live physics state of a flat ride (see phys.c). Kept in the save so a ride resumes mid-swing.
typedef struct {float x,z,a,vx,vz,w,px,pz,pa;int tgt;} Body;
typedef struct {float a,v,b,pa,pb,t,mass,g,lat,hit,gmax,gmin,latm,air,vmax;int ph,n,cyc;u32 seed;float load[24];Body o[24];} Flat;

enum{ST_CLEAN,ST_MECH,ST_FUN};
typedef struct {float x,z,px,pz,dx,dz;s16 tx,tz,job,timer;u8 used,type,state,dir;s8 lane;u8 pad[3];u32 seed;int done;} Staff;

enum{L_GATE,L_RIDES,L_STALLS,L_BUILD,L_LAND,L_UPKEEP,L_WAGES,L_STOCK,L_LOAN,L_N};
#define HIST 48
typedef struct {u8 kind;s8 good;s16 x,z;int day;char s[84];} News;
#define NNEWS 24

#define SAVEVER 3
typedef struct {
  u32 magic,version,size;
  int scenario;u32 seed;int n;
  s8 vh[MAPN+1][MAPN+1];s8 water;u8 biome,pad0[2];
  Tile t[MAPN*MAPN];
  Ride ride[MAXRIDE];Flat fl[MAXRIDE];Coaster co[MAXCOAST];
  Guest g[MAXGUEST];int ng;             // ng = high-water mark
  Staff st[MAXSTAFF];
  s64 cash,loan,loanmax;int gatefee;
  s64 led[HIST][L_N];float hcash[HIST],hguest[HIST],hrep[HIST],hval[HIST];int month;
  int tick,day;float rep;int guests,total_guests;
  int unlocked;float research;int rlevel;
  int goal_state,ad,adtimer;
  News news[NNEWS];int nnews;
  float gx,gz;s16 gatex,gatez;
  int stat_litter;float avg_happy;int sandbox;
  int weather,wtimer;float wet,sun;           // 0 clear, 1 cloud, 2 rain; sun = light level 0..1
  u32 rng;float spawnacc;int bat;float beauty[MAPN*MAPN];   // simulation state that must resume exactly
} World;
extern World*W;

// ---- catalogue ----------------------------------------------------------
enum{R_GALLOP,R_HALO,R_PLUMMET,R_DANDY,R_GALLEON,R_POTS,R_MANOR,R_COMET,R_BUMP,R_SLIDE,
     R_STEEL,R_TIMBER,R_JUNIOR,
     S_SPUDS,S_FIZZ,S_FROST,S_LOO,S_AID,S_BALLOON,R_N};
enum{RK_FLAT,RK_COASTER,RK_STALL};
typedef struct {const char*name,*desc;u8 kind,w,d,ent,ext,cap;int cost,upkeep,price;float thrill,force,queasy,run;float h;int unlock;u32 c0,c1,c2;} RideType;
static const RideType RT[R_N]={
 {"Gilded Gallop","A stately carousel. Gentle, and families love it.",RK_FLAT,3,3,0,2,20,90000,2600,250,3.0f,1.0f,1.2f,26,2.0f,0,0xD9453B,0xF6D79A,0x2E6F9E},
 {"Big Halo","An observation wheel with a view over the whole park.",RK_FLAT,4,2,0,3,24,145000,3200,300,3.9f,1.2f,1.0f,40,4.6f,0,0xF2F0E6,0x2F8F8B,0xF2A93B},
 {"Plummet","Slow up, a long pause, and a very fast way down.",RK_FLAT,2,2,0,1,12,210000,4200,450,7.0f,6.8f,3.6f,22,6.6f,2,0x3C4A6B,0xF25C3D,0xF6D257},
 {"Dandelion","Chair swings that lift and spread as they spin.",RK_FLAT,4,4,0,3,24,130000,3000,350,5.0f,3.6f,3.8f,26,3.6f,0,0xF4F1E4,0xE2575B,0x4AA96C},
 {"Tipsy Galleon","A swinging ship. The back row is the brave row.",RK_FLAT,4,2,0,3,24,120000,2900,350,5.4f,4.6f,5.0f,26,3.2f,1,0x7A4A2B,0xE8B64C,0xB33A3A},
 {"Whirlpots","Spinning pots on a spinning plate. Eat afterwards.",RK_FLAT,3,3,0,2,18,85000,2100,250,3.6f,2.4f,5.2f,24,1.2f,0,0x6C5BA7,0xF6E7C8,0xE77F67},
 {"Hollow Manor","A creaking house with things in the walls.",RK_FLAT,3,3,0,2,16,110000,2200,300,4.4f,1.8f,1.0f,30,2.6f,1,0x5B5470,0x8C9A7A,0xF0C05A},
 {"Comet Arm","A giant arm that swings right over the top.",RK_FLAT,3,2,0,2,16,260000,4800,500,7.4f,7.8f,6.4f,28,5.0f,4,0x2B2F45,0x35B6D6,0xF24E7C},
 {"Dodge and Bump","Little electric cars. The sign says no bumping.",RK_FLAT,4,3,0,3,20,105000,2500,300,4.2f,2.2f,1.4f,32,1.7f,0,0x35507A,0xF2C14E,0xD9483B},
 {"Spiral Slide","A lighthouse, a doormat and a lot of friction.",RK_FLAT,2,2,0,1,10,38000,900,150,2.8f,1.4f,1.4f,16,3.2f,0,0xF4F1E4,0xD9453B,0xF2C14E},
 {"Tempest","Steel coaster: loops, corkscrews and launches.",RK_COASTER,5,1,1,3,0,60000,5200,600,0,0,0,0,.6f,1,0xE4513B,0x34405E,0xF6D257},
 {"Old Growler","Wooden coaster: tall, loud and full of airtime.",RK_COASTER,5,1,1,3,0,48000,4600,500,0,0,0,0,.6f,0,0xF2EBDD,0x9A6A3C,0x8E2F2F},
 {"Ladybird","Small steel coaster for first-timers. No loops.",RK_COASTER,4,1,0,3,0,30000,2400,350,0,0,0,0,.6f,0,0x4AA96C,0xF6E7C8,0xD9453B},
 {"Loaded Spuds","Hot potatoes with everything on them.",RK_STALL,1,1,0,0,0,18000,500,350,0,0,0,0,1.2f,0,0xF2B632,0xFFF3DC,0xB9502F},
 {"Fizz Factory","Cold, bright and mostly bubbles.",RK_STALL,1,1,0,0,0,15000,450,250,0,0,0,0,1.2f,0,0x2FA6B8,0xF4FBFA,0xE2575B},
 {"Frosty Peak","Soft-serve in improbable heights.",RK_STALL,1,1,0,0,0,16000,480,280,0,0,0,0,1.2f,0,0xF29CB7,0xFFF7F0,0x7ACBB4},
 {"Restrooms","Everyone needs them. Nobody forgives a park without.",RK_STALL,1,1,0,0,0,12000,300,0,0,0,0,0,1.1f,0,0x5C7FA3,0xF1F1EA,0x2F4560},
 {"First Aid","A quiet chair for queasy guests.",RK_STALL,1,1,0,0,0,14000,420,0,0,0,0,0,1.1f,1,0xF6F6F2,0x3FA66B,0xC9D6DA},
 {"Balloon Cart","Colour on a string. Cheers people up.",RK_STALL,1,1,0,0,0,11000,320,300,0,0,0,0,1.2f,0,0xE2575B,0xF6D257,0x35B6D6},
};
enum{SC_NONE,SC_OAK,SC_PINE,SC_BIRCH,SC_PALM,SC_CACTUS,SC_SHRUB,SC_FLOWER,SC_ROCK,SC_FOUNTAIN,SC_ARCH,SC_FLAG,SC_N};
static const struct{const char*name;int cost;float beauty,h;} SCEN[SC_N]={{"",0,0,0},
 {"Oak",1800,.8f,1.5f},{"Pine",1600,.7f,1.8f},{"Birch",1700,.8f,1.5f},{"Palm",2200,.8f,1.6f},{"Cactus",1200,.5f,1},
 {"Shrub",700,.4f,.4f},{"Flower bed",1500,1.0f,.25f},{"Boulders",900,.3f,.5f},{"Fountain",9500,2.2f,.8f},{"Stone arch",7000,1.5f,1.5f},{"Banner",2500,.7f,1.4f}};
enum{F_NONE,F_BENCH,F_BIN,F_LAMP,F_N};
static const struct{const char*name;int cost;} FURN[F_N]={{"",0},{"Bench",600},{"Litter bin",400},{"Lamp",700}};

// ---- track runtime (rebuilt from pieces, never saved) -------------------
#define DS 0.1f
typedef struct {V3 p,t,u,k;float dy;u16 piece;u8 fl,ty;} TS_;
typedef struct {TS_*s;int n,cap;float len,station;float hold[40];int nhold;bool closed;} Track;
extern Track TK[MAXCOAST];

static inline float vtxh(int x,int z){return W->vh[z][x]*STEP;}
static float ground_at(float x,float z){
  int ix=clampi((int)floorf(x),0,MAPN-1),iz=clampi((int)floorf(z),0,MAPN-1);float fx=clampf(x-ix,0,1),fz=clampf(z-iz,0,1);
  float a=vtxh(ix,iz),b=vtxh(ix+1,iz),c=vtxh(ix+1,iz+1),d=vtxh(ix,iz+1);
  if(fabsf(a-c)<=fabsf(b-d)){ // split along a-c
    return fx>fz?a+(b-a)*fx+(c-b)*fz:a+(d-a)*fz+(c-d)*fx;
  }
  return fx+fz<1?a+(b-a)*fx+(d-a)*fz:c+(d-c)*(1-fx)+(b-c)*(1-fz);
}
static inline float tile_top(int x,int z){return MAXI(MAXI(vtxh(x,z),vtxh(x+1,z)),MAXI(vtxh(x+1,z+1),vtxh(x,z+1)));}
static inline float tile_low(int x,int z){return MINI(MINI(vtxh(x,z),vtxh(x+1,z)),MINI(vtxh(x+1,z+1),vtxh(x,z+1)));}
static inline bool tile_wet(int x,int z){return tile_low(x,z)<W->water*STEP-0.01f;}
static inline void rot_off(int rot,int lx,int lz,int*x,int*z){
  switch(rot&3){case 0:*x=lx;*z=lz;break;case 1:*x=lz;*z=-lx;break;case 2:*x=-lx;*z=-lz;break;default:*x=-lz;*z=lx;}
}
