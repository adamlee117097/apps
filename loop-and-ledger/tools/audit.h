// One check for each bug found in the December 2026 audit, so none of them can come back.
static int nbad;static void chk(bool ok,const char*w,...){va_list a;va_start(a,w);printf(ok?"ok   ":"FAIL ");vprintf(w,a);puts("");va_end(a);if(!ok)nbad++;}
static int flat_park(int type){ // one ride joined to the gate by a short street
  world_new(3);flatten_all();W->sandbox=1;lay(W->gatex,1,W->gatex,11,K_PATH);lay(W->gatex-12,14,W->gatex+12,14,K_PATH);lay(W->gatex,11,W->gatex,14,K_PATH);
  int id=put(type,W->gatex-6,18,2);if(id>=0)ride_open(id);path_dirty=true;paths_update();return id;
}
static int coaster_park(int style,const char*code){
  world_new(3);flatten_all();W->sandbox=1;int gx=W->gatex;
  for(int x=14;x<80;x+=3)for(int z=24;z<70;z+=6){int id=ride_place(R_STEEL+style,x,z,0);if(id<0)continue;if(design_apply(id,code)<0){ride_remove(id);continue;}coaster_changed(id);Ride*r=&W->ride[id];if(!W->co[r->coaster-1].ok){ride_remove(id);continue;}
    int s=r->ez-2;lay(gx,1,gx,s,K_PATH);lay(gx,s,MINI(r->ex,r->xx),s,K_PATH);lay(gx,s,MAXI(r->ex,r->xx),s,K_PATH);path_put(r->ex,s+1,K_QUEUE);path_put(r->xx,s+1,K_PATH);path_dirty=true;paths_update();if(!ride_can_open(id))return id;ride_remove(id);}
  return -1;
}
static void secs(float s){for(int i=0;i<(int)(s*32);i++)sim_tick();}
static void eager(int id){for(int i=0;i<W->ng;i++){Guest*g=&W->g[i];if(g->used&&g->state==G_WALK){g->dest=id;g->energy=1;g->cash=9000;g->happy=.8f;}}}   // everyone wants this ride
static void resave(const char*n){char p[600];snprintf(p,600,"%s%s.park",hdir,n);FILE*f=fopen(p,"wb");u32 c=checksum((u8*)W,sizeof(World));fwrite(W,1,sizeof(World),f);fwrite(&c,1,4,f);fclose(f);}
static int t_audit(void){
  // guests
  {int id=flat_park(R_GALLOP);put(S_SPUDS,W->gatex+4,13,0);W->ride[1].rot=2;ride_remove(1);int st=ride_place(S_SPUDS,W->gatex+4,13,2);ride_open(st);chk(ride_ready(st),"stall is open");int g=guest_spawn();secs(12);W->g[g].item=7;W->g[g].hunger=.95f;W->g[g].cash=9000;W->g[g].energy=1;for(int q=0;q<90;q++){secs(1);if(W->g[g].dest==id)W->g[g].dest=-1;}chk(W->g[g].hunger<.8f,"a guest holding a balloon still eats (hunger %.2f)",W->g[g].hunger);
   secs(60*20);Ride*r=&W->ride[id];chk(r->riders>30,"carousel carried %d riders",r->riders);
   ride_break(id);secs(4);int q0=r->nq;for(int i=0;i<MAXSTAFF;i++)W->st[i].used=0;secs(150);chk(r->nq==0,"queue of %d gives up on a broken ride (%d left)",q0,r->nq);
   ride_close(id);ride_open(id);chk(r->state==RS_BROKEN,"closing and opening does not repair a ride");
   staff_hire(ST_MECH,W->gatex,12);W->day=W->day/15*15;secs(200);chk(r->state==RS_OPEN&&!r->broken,"a mechanic does (state %d)",r->state);}
  {int id=flat_park(R_GALLOP);Ride*r=&W->ride[id];W->gatefee=0;W->rep=0;for(int i=0;i<40000;i++){W->spawnacc=-9;sim_tick();}int g=guest_spawn();for(int i=0;i<200000&&W->g[g].state!=G_RIDE&&W->g[g].used;i++){W->spawnacc=-9;W->g[g].dest=id;W->g[g].energy=1;sim_tick();}float w=0;while(!r->run&&w<100){W->spawnacc=-9;sim_tick();w+=TICK;}chk(w>10&&w<16,"after a long idle spell the first rider waits %.0f s, not minutes",w);}
  {world_new(3);flatten_all();W->sandbox=1;int id=ride_place(R_GALLOP,20,70,0);Ride*r=&W->ride[id];int len=r->ez-1-14;lay(r->ex,r->ez-1,r->ex,15,K_QUEUE);lay(r->xx,r->xz-1,r->xx,14,K_PATH);lay(r->xx,14,W->gatex,14,K_PATH);lay(r->ex,14,W->gatex,14,K_PATH);lay(W->gatex,1,W->gatex,14,K_PATH);path_dirty=true;paths_update();const char*e=ride_can_open(id);chk(!e,"a queue of %d tiles works%s%s",len,e?": ":"",e?e:"");}
  {int id=flat_park(R_GALLOP);Ride*r=&W->ride[id];ride_open(id);secs(400);int far=0,n=r->nq;for(int i=0;i<n;i++)W->g[r->q[i]].lost=0;ride_close(id);secs(20);for(int i=0;i<W->ng;i++)if(W->g[i].used&&W->g[i].lost>3)far++;chk(!far,"closing a ride with %d waiting strands nobody (%d)",n,far);}
  // trains
  {static const char*L[]={"fuUUUUUuf2fdDDDDDdfbfuUudDdff2fff!","fuUUUUUuf2fdDDDDDdfbffuUuddfff2fff!","fuUUUUuf2fdDDDDdfbfuudddfff!","fuUUUUUuf2fdDDDDDdfbfuUuff!","fuUUUUUuf3fdDDDDDdxxxxxbfuUdDff!","fuUUUUUuf2fbbbfdDDDDDdfffuUuff!"};
   for(int i=0;i<COUNT(L)+5;i++)for(int st=0;st<2;st++){int style=i<COUNT(L)?st:DES[i-COUNT(L)].style;if(i>=COUNT(L)&&st)continue;int id=coaster_park(style,i<COUNT(L)?L[i]:DES[i-COUNT(L)].code);if(id<0){printf("     layout %d does not run or fit\n",i);continue;}
     Ride*r=&W->ride[id];Coaster*c=&W->co[r->coaster-1];Track*k=&TK[r->coaster-1];int mx=clampi(k->nhold-1,1,MAXTRAIN);c->trains=mx;r->price=100;ride_open(id);float jolt=0,gap=1e9f;
     for(int q=0;q<32*420;q++){float v[4];for(int t=0;t<mx;t++)v[t]=c->tr[t].v;sim_tick();r->wear=0;if(q%32==0){eager(id);if(W->guests<150)guest_spawn();}for(int t=0;t<mx;t++){jolt=MAXI(jolt,v[t]-c->tr[t].v);for(int o=0;o<mx;o++)if(o!=t){float d=c->tr[o].s-c->tr[t].s;if(d<0)d+=k->len;gap=MINI(gap,d-c->cars*CARLEN);}}}
     int before=r->riders;for(int q=0;q<250;q++){secs(1);eager(id);}chk(r->riders>before&&r->state==RS_OPEN,"layout %d style %d: %d trains, %d dead blocks, still carrying riders",i,style,mx,c->deadblocks);chk(jolt*MPT/G_SI/TICK<2.2f,"  hardest slow-down %.1f g",jolt*MPT/G_SI/TICK);if(mx>1)chk(gap>.3f,"  trains never closer than %.1f m",gap*MPT);
     for(int g=0;g<MAXGUEST;g++)if(W->g[g].used&&W->g[g].state==G_QUEUE)queue_leave(id,g);r->price=9999999;float w=0;int on=1;while(on&&w<400){W->spawnacc=-9;sim_tick();w+=TICK;on=0;for(int t=0;t<mx;t++)on+=c->tr[t].state!=TR_LOAD?c->tr[t].nr:0;}chk(!on,"  with nobody waiting, everyone gets back in %.0f s",w);}}
  // money
  {world_new(0);W->cash=5000000;int id=-1;for(int z=12;z<60&&id<0;z+=3)for(int x=20;x<70&&id<0;x+=3)id=ride_place(R_TIMBER,x,z,0);open_builder(id);G.tslope=1;s64 a=W->cash;for(int i=0;i<20;i++){track_build_now();track_undo();}chk(W->cash==a,"build and undo 20 times costs nothing (%lld cents)",(long long)(W->cash-a));}
  // damaged saves whose checksum is right
  {big_park(true);for(int i=0;i<3000;i++)sim_tick();static World ok;memcpy(&ok,W,sizeof ok);resave("v");chk(world_load("v"),"a good save loads");
   #define BAD(what,...) do{memcpy(W,&ok,sizeof ok);__VA_ARGS__;resave("v");memcpy(W,&ok,sizeof ok);chk(!world_load("v"),"refused: %s",what);}while(0)
   int g=0;while(!W->g[g].used)g++;
   BAD("guest count",W->ng=2000000);BAD("queue size",W->ride[0].nq=30000);BAD("guest goal",W->g[g].dest=30000);BAD("scenario",W->scenario=900);BAD("ride type",W->ride[0].type=200);BAD("guest position",W->g[g].x=NAN);BAD("thought",W->g[g].thought=99);BAD("coaster pieces",W->co[2].used=1;W->co[2].np=100000);BAD("tile owner",W->t[500].ride=64;W->ride[63].used=0);BAD("ride physics",W->fl[1].v=INFINITY);BAD("staff",W->st[0].job=4000);}
  // clicks and keys
  {flat_park(R_GALLOP);game_load_done();G.title=false;SW=1600;SH=900;settle();in_key(KEY_ESC,true);frame(.016f);in_key(KEY_ESC,false);chk(G.menu,"Esc opens the menu");frame(.016f);in_key(KEY_ESC,true);frame(.016f);in_key(KEY_ESC,false);chk(!G.menu,"Esc closes it");
   int fires=0;for(int y=100;y<800;y+=23)for(int x=1240;x<1590;x+=29){G.sel=0;G.confirm=0;G.tab=0;set_tool(0,0);in_mouse(x,y);frame(.016f);in_button(0,true);int s0=W->ride[0].state;frame(.016f);if(G.confirm||W->ride[0].state!=s0||G.tool)fires++;in_button(0,false);frame(.016f);}chk(!fires,"one click never both selects and presses (%d)",fires);
   int sp=G.speed;in_key(' ',true);frame(.016f);in_key(' ',true);frame(.016f);in_key(' ',true);frame(.016f);in_key(' ',false);chk((G.speed==0)!=(sp==0),"holding Space toggles pause once");G.speed=1;
   W->sun=.3f;settle();world_save("s");G.speed=0;world_load("s");game_load_done();frame(.016f);chk(g_sun>=0&&g_sun<=1,"light level is right after loading (%.2f)",g_sun);}
  printf("audit: %d failures\n",nbad);return nbad;
}
