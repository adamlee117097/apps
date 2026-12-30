// Second round: one check for each bug the re-audit of 30 December 2026 confirmed.
static void at_tile(int x,int z){V3 q=cam_proj(&cam,v3(x+.5f,ground_at(x+.5f,z+.5f),z+.5f));in_mouse(q.x,q.y);}
static void tap(int key){in_key(key,true);frame(.016f);in_key(key,false);frame(.016f);}
static void press_at(float x,float y,int frames){in_mouse(x,y);frame(.016f);in_button(0,true);for(int i=0;i<frames;i++)frame(.016f);in_button(0,false);frame(.016f);}
static void drag_tiles(int x0,int z0,int x1,int z1){at_tile(x0,z0);frame(.016f);in_button(0,true);frame(.016f);at_tile(x1,z1);frame(.016f);frame(.016f);in_button(0,false);frame(.016f);}
static void open_ui(int x,int z){game_load_done();G.title=false;G.speed=0;SW=1600;SH=900;frame(.016f);look(x,z,48,.7f);settle();}
static int count_kind(int k){int n=0;for(int i=0;i<MAPN*MAPN;i++)n+=W->t[i].kind==k;return n;}
static int t_audit2(void){
  char p[600],q[610];
  // two rides side by side, queues dragged down to the same street with the mouse
  {world_new(3);flatten_all();W->sandbox=1;int gx=W->gatex;lay(gx,1,gx,12,K_PATH);lay(gx-14,12,gx+14,12,K_PATH);int a=-1,b=-1;
   for(int x=gx-10;x<gx+6&&a<0;x++){a=ride_place(R_GALLOP,x,18,0);if(a<0)continue;for(int x2=x+1;x2<x+9;x2++){int c=ride_place(R_GALLOP,x2,18,0);if(c<0)continue;if(abs(W->ride[c].ex-W->ride[a].ex)<=6){b=c;break;}ride_remove(c);}break;}
   Ride*A=&W->ride[a];int bent=A->ex+1;open_ui(gx,14);set_tool(T_QUEUE,0);frame(.016f);drag_tiles(A->ex,A->ez-1,A->ex,13);lay(A->xx,A->xz-1,A->xx,12,K_PATH);path_dirty=true;paths_update();ride_open(a);chk(!ride_can_open(a),"first queue reaches the street");
   drag_tiles(bent,16,bent,13);paths_update();chk(!ride_can_open(a),"a second queue in the next column leaves the first ride open (%s)",ride_can_open(a)?ride_can_open(a):"yes");(void)b;
   int n=count_kind(K_PATH);drag_tiles(gx+8,15,gx+8,12);chk(count_kind(K_PATH)==n&&W->t[TIDX(gx+8,13)].kind==K_QUEUE&&W->t[TIDX(gx+8,12)].kind==K_PATH,"a queue dragged on to a path stops at its edge");
   drag_tiles(gx+8,15,gx+8,10);chk(W->t[TIDX(gx+8,12)].kind==K_PATH&&W->t[TIDX(gx+8,11)].kind==K_NONE,"a queue dragged across a path does not cut it");
   set_tool(T_PATH,0);n=count_kind(K_PATH);at_tile(gx+4,14);frame(.016f);in_button(0,true);frame(.016f);at_tile(gx+7,14);frame(.016f);frame(.016f);in_mouse(SW/2.f,SH-50.f);frame(.016f);frame(.016f);in_button(0,false);frame(.016f);chk(count_kind(K_PATH)==n+4,"a path let go over the toolbar is still built (%d tiles)",count_kind(K_PATH)-n);
   // bulldozer under the question box
   W->sandbox=0;W->cash=9999900;for(int z=0;z<MAPN;z++)for(int x=0;x<MAPN;x++){Tile*t=&W->t[TIDX(x,z)];if(!t->kind&&!t->ride)t->scen=1;}mark_all();settle();set_tool(T_DOZE,0);int sc=0,s2=0;at_tile(A->x+1,A->z+1);frame(.016f);for(int i=0;i<MAPN*MAPN;i++)sc+=W->t[i].scen;press_at(In.mx,In.my,3);chk(G.confirm==a+1,"bulldozing a ride asks first");press_at(SW/2.f-90,SH/2.f+40,6);for(int i=0;i<MAPN*MAPN;i++)s2+=W->t[i].scen;chk(!G.confirm&&sc==s2&&A->used,"answering touches nothing under the box (%d)",sc-s2);
   // a move and a press inside one frame
   set_tool(T_SCEN,2);at_tile(gx,20);frame(.016f);frame(.016f);s64 c=W->cash;in_mouse(SW/2.f,SH-50.f);in_button(0,true);frame(.016f);in_button(0,false);frame(.016f);chk(W->cash==c,"a click that jumps on to the toolbar does not plant a tree");
   W->cash=10000;G.tab=0;set_tool(T_RIDE,R_GALLOP);for(int z=0;z<MAPN*MAPN;z++)W->t[z].scen=0;at_tile(gx+10,26);frame(.016f);frame(.016f);chk(G.why&&strstr(G.why,"money"),"the preview says when there is not enough money");
   W->cash=9999900;set_tool(T_RIDE,S_FIZZ);G.rot=0;int warned=0;for(int r=0;r<4;r++){G.rot=r;at_tile(gx+3,13);frame(.016f);frame(.016f);warned+=G.warn!=0;}chk(warned==3,"a stall facing away from the path is pointed out (%d of 4)",warned);}
  // queues that must join, and queues that must not
  {world_new(3);flatten_all();W->sandbox=1;int gx=W->gatex;lay(gx,1,gx,12,K_PATH);lay(gx-14,12,gx+14,12,K_PATH);int b=-1,a=-1;for(int x=gx-10;x<gx+6&&b<0;x++)b=ride_place(R_GALLOP,x,15,0);Ride*B=&W->ride[b];
   while(B->ez-1!=13&&B->used){int x=B->x,z=B->z,d=B->ez-1>13?-1:1;ride_remove(b);b=ride_place(R_GALLOP,x,z+d,0);if(b<0)break;B=&W->ride[b];}
   for(int z=B->z+4;z<34&&a<0;z++)for(int x=B->x-6;x<B->x+9&&a<0;x++){a=ride_place(R_GALLOP,x,z,0);if(a>=0&&abs(W->ride[a].ex-B->ex)!=1){ride_remove(a);a=-1;}}
   lay(B->xx,B->xz-1,B->xx,12,K_PATH);path_dirty=true;paths_update();ride_open(b);Ride*A=&W->ride[a];open_ui(gx,18);chk(a>=0&&!ride_can_open(b),"a ride with a one-tile queue is open");
   bool free=true;for(int z=13;z<A->ez-1;z++)if(W->t[TIDX(A->ex,z)].ride)free=false;if(free){set_tool(T_QUEUE,0);frame(.016f);drag_tiles(A->ex,13,A->ex,A->ez-2);paths_update();chk(!ride_can_open(b),"a queue drawn up from the street beside it leaves it open");chk(qp[a].ok,"and reaches its own ride");}else puts("     (no free column for the one-tile case)");}
  for(int k=0;k<2;k++){int ty=k?R_SLIDE:R_PLUMMET;world_new(3);flatten_all();W->sandbox=1;int gx=W->gatex;lay(gx,1,gx,12,K_PATH);lay(gx-14,12,gx+14,12,K_PATH);int id=ride_place(ty,gx+5,24,0);Ride*r=&W->ride[id];lay(r->xx,r->xz-1,r->xx,12,K_PATH);open_ui(gx,16);set_tool(T_QUEUE,0);frame(.016f);drag_tiles(r->ex,r->ez-1,r->ex,18);drag_tiles(r->ex,17,r->ex,13);paths_update();int n=r->ez-13;chk(qp[id].n==n,"%s: a queue laid in two goes is one queue (%d of %d tiles)",r->name,qp[id].n,n);
   path_put(r->ex,16,K_NONE);frame(.016f);set_tool(T_QUEUE,0);drag_tiles(r->ex,16,r->ex,16);paths_update();chk(qp[id].n==n,"  and can be mended (%d)",qp[id].n);
   int ex=r->ex;ride_remove(id);id=-1;for(int x=gx-8;x<gx+12&&id<0;x++){id=ride_place(ty,x,26,0);if(id>=0&&W->ride[id].ex!=ex-1){ride_remove(id);id=-1;}}if(id>=0){r=&W->ride[id];bool clear=true;for(int z=13;z<r->ez-1;z++)if(W->t[TIDX(r->ex,z)].kind)clear=false;if(clear){set_tool(T_QUEUE,0);frame(.016f);drag_tiles(r->ex,r->ez-1,r->ex,13);paths_update();chk(qp[id].ok,"  a leftover queue next door does not swallow a new one");}}}
  // saves
  {snprintf(p,600,"%sauto0.park",hdir);remove(p);snprintf(p,600,"%sauto2.park",hdir);remove(p);world_new(0);game_load_done();G.title=false;W->day=500;G.own=true;autosave();start_world(2);G.title=false;chk(autosave()&&!save_exists("auto2"),"an untouched new park is not autosaved");W->gatefee+=50;autosave();chk(save_exists("auto2"),"one whose gate price changed is");chk(world_load("auto0")&&W->day==500&&W->scenario==0,"starting another park keeps the first one's autosave");
   game_load_done();G.title=false;W->day=100;world_save("saved0");load_slot("saved0");autosave();chk(world_load("auto0")&&W->day==500,"looking at an older saved park leaves the newer autosave alone");
   load_slot("saved0");W->gatefee+=50;autosave();chk(world_load("auto0")&&W->day==100&&world_load("replaced")&&W->day==500,"changing it keeps the replaced autosave");
   snprintf(p,600,"%ssolo.park",hdir);snprintf(q,610,"%s.bak",p);world_save("solo");remove(q);rename(p,q);chk(save_exists("solo")&&world_load("solo"),"a save with only its backup left can be loaded");
   big_park(true);static World ok;memcpy(&ok,W,sizeof ok);W->rlevel=60;resave("v");memcpy(W,&ok,sizeof ok);chk(!world_load("v"),"refused: workshop level");W->ride[2].col[0]=255;resave("v");memcpy(W,&ok,sizeof ok);chk(!world_load("v"),"refused: ride colour");}
  // money and goals
  {world_new(0);W->cash=5000000;for(int i=0;i<3;i++)staff_hire(i,W->gatex,2);int m=W->month;while(W->month<m+2)sim_tick();for(int i=0;i<MAXSTAFF;i++)W->st[i].used=0;s64 w=W->led[1][L_WAGES];chk(w==-(24000+36000+30000)/4,"a month's wages are unchanged (%lld)",(long long)w);
   chk(W->goal_state==0,"goal open");W->hguest[0]=W->hguest[1]=9999;W->hrep[0]=W->hrep[1]=99;int g0=W->guests;W->guests=9999;W->rep=.99f;for(int i=0;i<3;i++){if(i==0){W->hguest[0]=0;}int d=W->month;W->day=W->day/30*30+29;W->guests=9999;W->rep=.99f;month_end();(void)d;chk(W->goal_state==(i==2),"goal after %d good months: %s",i+1,W->goal_state?"met":"open");}W->guests=g0;}
  {int id=flat_park(R_GALLOP);Ride*r=&W->ride[id];(void)r;int st=ride_place(S_FIZZ,W->gatex+4,13,2);ride_open(st);int g=guest_spawn();W->g[g].cash=90000;W->g[g].ride=st;W->g[g].state=G_SHOP;W->ride[st].price=3000;int c=W->g[g].cash;guest_shop(&W->g[g]);chk(W->g[g].cash==c,"a guest will not pay a stall price that jumped up");
   for(int i=0;i<MAXSTAFF;i++)W->st[i].used=0;staff_hire(ST_MECH,W->gatex,12);ride_break(id);for(int i=0;i<200*32&&!(r->mech>=0&&W->st[r->mech].state==2);i++)sim_tick();chk(r->mech>=0,"a mechanic starts the repair");ride_close(id);bool gone=false;for(int i=0;i<32*20;i++){sim_tick();if(!r->broken)gone=true;}chk(gone&&r->state==RS_CLOSED,"closing during a repair keeps the repair");}
  // trains
  {float vm[2];for(int k=0;k<2;k++){static const char*C[2]={"^^ffffffff","fff^^fffff"};world_new(3);flatten_all();W->sandbox=1;int id=ride_place(R_STEEL,30,40,0);if(design_apply(id,C[k])<0)puts("does not fit");Track*t=&TK[0];coaster_changed(id);float s=t->station,v=.9f;vm[k]=0;for(int i=0;i<128*12&&s<t->len-.1f;i++){train_step(t,0,5,0,&s,&v,1/128.f,-1);vm[k]=MAXI(vm[k],v);}}chk(vm[0]>vm[1]*.93f,"launches next to the station work (%.1f against %.1f)",vm[0],vm[1]);}
  {int id=coaster_park(1,"fuUUUUUuf2fdDDDDDdfbfuUudDdff2fff!");Ride*r=&W->ride[id];Coaster*c=&W->co[r->coaster-1];c->trains=clampi(TK[r->coaster-1].nhold-1,1,MAXTRAIN);chk(c->trains>1,"%d trains",c->trains);coaster_reset_trains(r->coaster-1);ride_open(id);W->gatefee=99999;float jerk=0;for(int i=0;i<32*900;i++){W->spawnacc=-9;sim_tick();}chk(r->wear==0,"a coaster nobody rides does not wear (%.1f)",r->wear);
   for(int i=0;i<32*300;i++){W->spawnacc=-9;if(i%32==0){W->gatefee=0;eager(id);if(W->guests<60)guest_spawn();}float v[4];for(int t=0;t<c->trains;t++)v[t]=c->tr[t].v;sim_tick();for(int t=0;t<c->trains;t++)jerk=MAXI(jerk,fabsf(c->tr[t].v-v[t])*MPT/G_SI/TICK);}chk(jerk<1.8f&&r->riders>0,"trains start and stop smoothly: at most %.1f g along the track",jerk);}
  {float worst=0;for(int n=1;n<=16;n++)for(int k=0;k<60;k++){static Flat f;float seat[64];for(int i=0;i<64;i++)seat[i]=45+(k*37+i*13)%50;flat_init(R_COMET,&f,k+n*100);flat_begin(R_COMET,&f,seat,n);float t=0;while(!flat_step1(R_COMET,&f)&&t<200)t+=1/128.f;worst=MAXI(worst,t);}chk(worst<75,"Comet Arm always gets home soon (longest %.0f s)",worst);}
  // builder
  {world_new(0);W->cash=90000000;flatten_all();int id=-1;for(int z=30;z<60&&id<0;z+=3)for(int x=30;x<70&&id<0;x+=3)id=ride_place(R_TIMBER,x,z,0);Ride*r=&W->ride[id];Coaster*c=&W->co[r->coaster-1];open_ui(r->x,r->z);open_builder(id);est_update();
   G.tside=1;G.tslope=1;track_build_now();track_build_now();chk(c->p[c->np-1].type==P_TURN&&c->p[c->np-1].s0==1,"right and up builds a climbing turn");chk(c->p[c->np-1].flags&PF_CHAIN,"a slow climbing turn gets a lift chain");
   int np=c->np;s64 cash=W->cash;G.speed=1;tap(' ');chk(c->np==np&&G.speed==0,"Space pauses while building track");float len=TK[0].len;W->cash=0;track_build_now();chk(c->np==np&&fabsf(TK[0].len-len)<.01f,"a piece you can't afford leaves no trace");W->cash=cash;
   G.tab=TAB_LEDGER;frame(.016f);tap(KEY_ESC);chk(G.tab==0&&G.tool==T_TRACK,"Esc closes the ledger, not the builder");G.tab=TAB_LEDGER;frame(.016f);press_at(PX(12)+PX(520)-PX(23),PX(66)+PX(23),2);chk(G.tab==0&&G.tool==T_TRACK,"so does its X");
   r->riders=50;open_builder(id);cash=W->cash;int full=piece_cost(&c->p[c->np-1],1);track_undo();chk(W->cash-cash==full/2,"used track sells for half");G.tside=0;G.tslope=1;cash=W->cash;track_build_now();track_undo();chk(W->cash==cash,"a piece laid just now is refunded in full");
   int hits=0;static const int SZ[5][2]={{1040,680},{1152,720},{1280,720},{1366,768},{1600,900}};for(int s=0;s<5;s++){SW=SZ[s][0];SH=SZ[s][1];set_tool(0,0);frame(.016f);settle();for(int y=PX(66);y<PX(66)+PX(340);y++){set_tool(0,0);G.sel=SEL_RIDE;G.selid=id;int n=c->np;in_mouse(fbw-PX(12)-PX(330)+PX(60),y);frame(.016f);in_button(0,true);frame(.016f);in_button(0,false);if(c->np!=n)hits++;frame(.016f);G.confirm=0;}}chk(!hits,"Edit track never also builds a piece (%d)",hits);}
  {u32 s=77;int n=0,bad=0;for(int k=0;k<260;k++){world_new(3);flatten_all();W->sandbox=1;int id=ride_place(R_STEEL+k%3,40,40,k%4);if(id<0)continue;open_builder(id);for(int i=0;i<9;i++){G.tslope=(int)(rng_next(&s)%4)-1;G.tside=(int)(rng_next(&s)%3)-1;G.trad=rng_next(&s)%4;track_build_now();}track_finish();Coaster*c=&W->co[0];if(c->closed){n++;if(c->failed==1&&G.estok)bad++;}}chk(!bad,"%d finished tracks: a stall always shows its marker (%d missing)",n,bad);}
  printf("audit2: %d failures\n",nbad);return nbad;
}
// Pictures of the screens the second round changed, at the smallest window and at full HD.
static int t_shots(void){
  static const int SZ[2][2]={{1040,680},{1920,1080}};char n[40];big_park(true);W->scenario=0;G.title=false;world_save("saved0");
  for(int s=0;s<2;s++){SW=SZ[s][0];SH=SZ[s][1];
    #define SHOT(name) do{settle();snprintf(n,40,"%s_%d.ppm",name,SH);shot(n);}while(0)
    world_new(0);game_load_done();G.title=true;SHOT("title");G.askstart=1;SHOT("ask");G.askstart=0;
    G.title=false;look(48,14,44,.7f);settle();set_tool(T_RIDE,R_TIMBER);G.design=0;at_tile(40,8);SHOT("station");set_tool(T_RIDE,S_FIZZ);G.rot=1;at_tile(44,6);SHOT("stall");G.rot=0;
    int id=ride_place(R_TIMBER,40,12,0);open_builder(id);est_update();G.tslope=1;for(int i=0;i<4;i++)track_build_now();SHOT("builder");set_tool(0,0);G.sel=SEL_RIDE;G.selid=id;SHOT("unfinished");G.sel=0;G.tab=TAB_PARK;SHOT("park");G.tab=0;G.menu=true;SHOT("menu");G.menu=false;}
  return 0;
}
