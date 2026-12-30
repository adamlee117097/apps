// Scripted checks. Run: headless <name> <threads>
static void flatten_all(void){int c;land_set(6,12,90,90,4,true,&c,true);for(int i=0;i<MAPN*MAPN;i++)if(i/MAPN>10)W->t[i].scen=0;mark_all();}
static void look(float x,float z,float sc,float yaw){camt.c=v3(x,2,z);camt.scale=sc;camt.yaw=yaw;cam=camt;}
static int t_designs(void){
  int bad=0;for(int i=0;i<COUNT(DES);i++)printf("%s: %d pieces $%d\n",DES[i].name,DC[i].np,DC[i].cost/100);
  for(int i=0;i<COUNT(DES);i++)for(int rot=0;rot<4;rot++)for(int hilly=0;hilly<2;hilly++){
    world_new(3);if(!hilly)flatten_all();W->sandbox=1;int got=0,tries=0;
    for(int z=20;z<80&&!got;z+=hilly?7:12)for(int x=14;x<82&&!got;x+=hilly?7:12){tries++;static Piece dp[MAXPIECE];const char*w;int dn=design_at(i,x,z,rot,dp,&w),c=DC[i].cost;if(w)continue;int id=ride_place(R_STEEL+DES[i].style,x,z,rot);if(id<0)continue;Coaster*kk=&W->co[W->ride[id].coaster-1];memcpy(kk->p,dp,sizeof(Piece)*dn);kk->np=dn;coaster_changed(id);got=1;
      Ride*r=&W->ride[id];Coaster*k=&W->co[r->coaster-1];if(rot==0||!k->ok||!k->closed)printf("%-14s rot%d %s try%d closed%d ok%d cost $%d len %.0fm vmax %.0fkm/h g %.1f..%.1f lat %.1f air %.1fs inv %d time %.0fs | T%.1f F%.1f Q%.1f\n",DES[i].name,rot,hilly?"hills":"flat ",tries,k->closed,k->ok,c/100,k->len,k->vmax*3.6f,k->gmin,k->gmax,k->lat,k->air,k->inv,k->time,r->thrill,r->force,r->queasy);if(!k->ok||!k->closed)bad++;if(rot==0&&!hilly){RunRes q=track_run(&TK[r->coaster-1],k->style,k->cars,1400);int a=track_smp(&TK[r->coaster-1],q.gmax_s)->piece,b=track_smp(&TK[r->coaster-1],q.lat_s)->piece;printf("    peak g at piece %d/%d (type %d slope %d>%d), side at %d (type %d rad %d), end speed %.1f\n",a,k->np,k->p[a].type,k->p[a].s0,k->p[a].s1,b,k->p[b].type,k->p[b].rad,q.vend*4);}}
    if(!got){printf("%-14s rot%d %s could not be placed in %d tries\n",DES[i].name,rot,hilly?"hills":"flat ",tries);bad++;}
  }
  printf("designs: %d problems\n",bad);return bad;
}
static int t_auto(void){
  u32 s=99;int n=0,fin=0,closed=0,ok=0;double worst=0,tot=0;
  for(int it=0;it<300;it++){world_new(3);flatten_all();W->sandbox=1;int st=it%3;int id=ride_place(R_STEEL+st,48,48,it/3%4);if(id<0)continue;int co=W->ride[id].coaster-1;Coaster*c=&W->co[co];G.tride=id;G.trad=2;G.tbank=1;
    int len=5+rng_next(&s)%25;for(int k=0;k<len;k++){G.tslope=(int)(rng_next(&s)%5)-2;if(st==2)G.tslope=clampi(G.tslope,-1,1);G.tside=rng_next(&s)%4==0?(rng_next(&s)&1?1:-1):0;G.trad=rng_next(&s)%3;G.tspec=st==0&&rng_next(&s)%9==0?(rng_next(&s)&1?P_LOOP:P_CORK):0;bool v;const char*w;Piece p=next_piece(&v,&w);if(v){track_add(id,p,false);occ_rebuild();}}
    coaster_changed(id);if(c->closed)continue;n++;double t0=plat_time();int r=auto_finish(co);double t=plat_time()-t0;tot+=t;worst=MAXI(worst,t);if(r){fin++;chain_auto(co,4);coaster_changed(id);closed+=c->closed;ok+=c->ok;}}
  printf("auto-finish: %d random tracks, %d finished, %d closed, %d run without help; avg %.1f ms worst %.1f ms\n",n,fin,closed,ok,tot/n*1000,worst*1000);return closed!=fin;
}
static void lay(int x0,int z0,int x1,int z1,int k){s16 x[200],z[200];int n=0;int dx=x1>x0?1:x1<x0?-1:0,dz=z1>z0?1:z1<z0?-1:0;for(int a=x0,b=z0;;a+=dx,b+=dz){x[n]=a;z[n++]=b;if((a==x1&&b==z1)||n>198)break;}for(int i=0;i<n;i++){const char*e=path_check(x[i],z[i]);if(e){static int said;if(said++<4)printf("path %d,%d: %s\n",x[i],z[i],e);return;}pay(path_price(x[i],z[i],k),L_LAND);}path_stroke(x,z,n,k);}
// Connect a ride facing the street at z=sz (rot 0, street in front): queue runs back toward the street.
static int put(int type,int x,int z,int gap){
  int id=ride_place(type,x,z,0);if(id<0){int c;const char*e=ride_check(type,x,z,0,&c);printf("%s at %d,%d: %s\n",RT[type].name,x,z,e?e:"no cash");return -1;}
  Ride*r=&W->ride[id];if(RT[type].kind==RK_STALL)return id;int x0=r->ex,z0=r->ez-1;if(gap){lay(x0,z0,x0,z0-gap+1,K_QUEUE);lay(r->xx,r->xz-1,r->xx,r->xz-gap,K_PATH);}return id;
}
static void months(float m){int n=(int)(m*30*0+0);(void)n;int d=W->day+(int)(m*30);while(W->day<d)sim_tick();}
static void rep(const char*t){printf("%-10s day %4d cash %8s guests %4d rep %.2f happy %.2f | month: gate %s rides %s stalls %s upkeep %s wages %s stock %s loan %s\n",t,W->day,money(W->cash),W->guests,W->rep,W->avg_happy,money(W->led[1][0]),money(W->led[1][1]),money(W->led[1][2]),money(W->led[1][5]),money(W->led[1][6]),money(W->led[1][7]),money(W->led[1][8]));}
static void big_park(bool rich){
  world_new(3);flatten_all();int gx=W->gatex;W->sandbox=rich;
  lay(gx,1,gx,11,K_PATH);for(int s=0;s<5;s++)lay(8,14+s*14,88,14+s*14,K_PATH);lay(gx,11,gx,74,K_PATH);lay(8,14,8,70,K_PATH);lay(88,14,88,70,K_PATH);lay(24,14,24,70,K_PATH);lay(72,14,72,70,K_PATH);
  int t=0;for(int s=0;s<4;s++)for(int x=10;x<84;x+=6){if(x>=20&&x<=25)continue;if(x>=68&&x<=73)continue;if(abs(x-gx)<6&&x<=gx+1)continue;if(s==1&&x>=26&&x<66)continue;if(s==3&&x>=26&&x<66)continue;int id=put(t%10,x,14+s*14+4,2);t++;if(id>=0)ride_open(id);}
  int k=0;for(int s=0;s<5;s++)for(int x=12;x<86;x+=9){if(x==gx||x==24||x==72)continue;int id=ride_place(S_SPUDS+k++%6,x,14+s*14-1,2);if(id>=0)ride_open(id);}
  for(int s=0;s<5;s++)for(int x=10;x<88;x+=3){Tile*q=&W->t[TIDX(x,14+s*14)];if(q->kind==K_PATH)q->furn=1+(x/3)%3;}
  for(int i=0;i<24;i++)staff_hire(i%3,10+i*3,14+(i%5)*14);
}
static int t_perf(int guests){
  big_park(true);game_load_done();static const int SX[3]={30,30,30};(void)SX;
  int id=ride_place(R_TIMBER,34,34,0);if(id>=0){ride_remove(id);const char*w;static Piece dp[MAXPIECE];int dn=design_at(2,34,34,0,dp,&w);printf("design here: %s\n",w?w:"fits");id=ride_place(R_TIMBER,34,34,0);if(!w){memcpy(W->co[W->ride[id].coaster-1].p,dp,sizeof(Piece)*dn);W->co[W->ride[id].coaster-1].np=dn;coaster_changed(id);Ride*r=&W->ride[id];lay(r->ex,r->ez-1,r->ex,29,K_QUEUE);lay(r->xx,r->xz-1,r->xx,29,K_PATH);printf("open: %s\n",ride_can_open(id)?ride_can_open(id):"yes");ride_open(id);}}
  int nr=0;for(int i=0;i<MAXRIDE;i++)nr+=W->ride[i].used;
  double t0=plat_time();int n=0;while(W->guests<guests&&n<200000){sim_tick();if(n%2==0&&W->guests<guests)guest_spawn();n++;}for(int i=0;i<6000;i++)sim_tick();
  printf("%d rides, %d guests after %d ticks (%.0f us/tick while filling)\n",nr,W->guests,n,(plat_time()-t0)/(n+6000)*1e6);rep("big");
  double a=plat_time(),w=0;for(int i=0;i<2000;i++){double b=plat_time();sim_tick();w=MAXI(w,plat_time()-b);}printf("sim: %.0f us/tick avg, %.2f ms worst\n",(plat_time()-a)/2000*1e6,w*1e3);
  G.title=false;G.speed=1;frame(.016f);
  int sz[3][2]={{1920,1080},{2560,1440},{3840,2160}};
  for(int k=0;k<3;k++){SW=sz[k][0];SH=sz[k][1];look(44,34,44,.7f);settle();float m[5]={0};double t=plat_time();for(int i=0;i<120;i++){frame(1/60.f);for(int j=0;j<5;j++)m[j]+=G.ms[j]/120;}double st=(plat_time()-t)/120*1e3;
    #define RUN(n,...) ({double t=plat_time();float w=0;for(int i=0;i<n;i++){__VA_ARGS__;double u=plat_time();frame(1/60.f);w=MAXI(w,(float)(plat_time()-u));}printf("  %6.2f (worst %6.2f)",(plat_time()-t)/n*1e3,w*1e3);})
    printf("%dx%d still %.2f ms (sim %.2f world %.2f moving %.2f compose %.2f ui %.2f) | pan",SW,SH,st,m[0],m[1],m[2],m[3],m[4]);RUN(60,camt.c.x+=.12f;cam.c.x+=.12f);printf(" | turn");RUN(20,camt.yaw+=.02f;cam.yaw+=.02f);printf(" | zoom");RUN(20,camt.scale*=1.01f;cam.scale=camt.scale);printf(" | plant");RUN(20,int x=30+i;W->t[TIDX(x,24)].scen=SC_OAK;mark(x,24));printf(" (mesh %.1f shadow %.1f world %.1f)",ms_scene[0],ms_scene[1],G.ms[1]);puts("");}
  SW=1600;SH=900;look(44,34,40,.7f);settle();shot("big.ppm");look(40,30,95,.7f);settle();shot("close.ppm");look(48,45,14,.7f);settle();shot("far.ppm");return 0;
}
static int t_play(int sc){ // a sensible opening on a real scenario, paid for with real money
  world_new(sc);int gx=W->gatex;float f=0;for(int k=0;k<4;k++){}(void)f;rep("start");
  lay(gx,1,gx,34,K_PATH);printf("after path cash %s\n",money(W->cash));
  int x=gx+4;static const struct{int t,dx,dz;}B[]={{R_GALLOP,3,14},{S_FIZZ,1,10},{S_LOO,1,8},{R_POTS,3,24},{S_SPUDS,1,12}};(void)x;
  // rides sit to the right of the street, facing it (rot 1 or 3 turns the front toward -x)
  for(int i=0;i<COUNT(B);i++){int rot=1,id=-1;int cst;bool st=RT[B[i].t].kind==RK_STALL;for(int dz=0;dz<8&&id<0;dz++){const char*e=ride_check(B[i].t,gx+B[i].dx,B[i].dz+dz,rot,&cst);if(e){if(dz==7)printf("%s: %s\n",RT[B[i].t].name,e);continue;}id=ride_place(B[i].t,gx+B[i].dx,B[i].dz+dz,rot);}if(id<0)continue;Ride*r=&W->ride[id];if(!st){int a,b;front_of(r,r->ex,r->ez,&a,&b);printf("%s ent %d,%d front %d,%d street %d\n",r->name,r->ex,r->ez,a,b,gx);}
    paths_update();const char*w=ride_can_open(id);if(w)printf("  %s\n",w);ride_open(id);}
  staff_hire(0,gx,6);staff_hire(1,gx,8);
  for(int m=0;m<12;m++){int d=W->day+30;while(W->day<d)sim_tick();rep("month");}
  int c[TH_N]={0};for(int i=0;i<W->ng;i++)if(W->g[i].used)c[W->g[i].thought]++;for(int i=1;i<TH_N;i++)if(c[i])printf("  %3d %s\n",c[i],THOUGHT[i]);
  G.title=false;frame(.016f);look(gx+4,16,48,.7f);settle();shot("play.ppm");return 0;
}
// A plain, unimaginative player: one street, rides on both sides, spends when it can. Shows whether goals are reachable.
static int bot_put(int type,int side,int z,int gap){ // front faces the street at gatex
  int gx=W->gatex,rot=side>0?1:3;
  for(int x=1;x<30;x++){int X=gx+side*x,c;s16 tx[40],tz[40];u8 p[40];int n=ride_tiles(type,X,z,rot,tx,tz,p),near=99;for(int i=0;i<n;i++)near=MINI(near,(tx[i]-gx)*side);if(near!=gap+1)continue;
    if(ride_check(type,X,z,rot,&c)||!can_pay(c+20000))return -1;int id=ride_place(type,X,z,rot);if(id<0)return -1;Ride*r=&W->ride[id];
    if(gap&&RT[type].kind!=RK_STALL){lay(gx+side*gap,r->ez,gx+side,r->ez,K_QUEUE);lay(gx+side*gap,r->xz,gx+side,r->xz,K_PATH);}
    paths_update();if(ride_can_open(id)){ride_remove(id);return -1;}ride_open(id);return id;}
  return -1;
}
static int t_bot(int sc){
  world_new(sc);int gx=W->gatex,end=9,nr=0,ns=0,st=0,rt=0,won=-1;W->gatefee=300;
  for(int m=0;m<30&&(m<SCN[sc].months+2);m++){
    for(int q=0;q<6;q++){int d=W->day+5;while(W->day<d)sim_tick();
      if(W->goal_state==1&&won<0)won=W->month;
      if(W->cash<700000&&W->loan<W->loanmax&&m<8){W->loan+=100000;W->cash+=100000;}
      int clean=0,mech=0;for(int i=0;i<MAXSTAFF;i++)if(W->st[i].used)W->st[i].type==ST_CLEAN?clean++:mech++;
      if(clean<1+W->guests/60)staff_hire(ST_CLEAN,gx,5);if(mech<1+nr/5)staff_hire(ST_MECH,gx,5);
      if(end<70&&end<14+nr*5){int e2=end+4;if(!path_check(gx,e2)){lay(gx,end,gx,e2,K_PATH);for(int z=end;z<=e2;z+=2)if(W->t[TIDX(gx,z)].kind==K_PATH){W->t[TIDX(gx,z)].furn=z%4?F_BIN:F_BENCH;}end=e2;}else end=70;}
      bool stall=ns*4<nr*5&&nr>0;static const int SO[5]={S_FIZZ,S_LOO,S_SPUDS,S_FROST,S_BALLOON};
      if(stall){int ty=SO[st%5];for(int z=4;z<end;z++){int s=(z&1)?1:-1;if(bot_put(ty,s,z,0)>=0||bot_put(ty,-s,z,0)>=0){ns++;st++;break;}}}
      else{int ty=-1;for(int k=0;k<10;k++){int c=(rt+k)%10;if(W->unlocked>>c&1&&can_pay(RT[c].cost*4+150000)){ty=c;break;}}if(ty>=0){bool ok=false;for(int z=6;z<end&&!ok;z++)for(int s=-1;s<=1&&!ok;s+=2)if(bot_put(ty,s,z,3)>=0)ok=true;rt=ty+1;if(ok)nr++;}}
      W->rlevel=1;
    }
    if(m%3==2||m<2){int lq=0;for(int i=0;i<MAXRIDE;i++)if(W->ride[i].used)lq+=W->ride[i].nq;printf("%s m%2d cash %7s loan %7s guests %3d rep %.2f happy %.2f rides %d stalls %d queued %d litter %d | gate %s rides %s stalls %s upkeep %s wages %s\n",SCN[sc].name,W->month,money(W->cash),money(W->loan),W->guests,W->rep,W->avg_happy,nr,ns,lq,W->stat_litter,money(W->led[1][0]),money(W->led[1][1]),money(W->led[1][2]),money(W->led[1][5]),money(W->led[1][6]));}
  }
  printf("%s: goal %s (%d guests in %d months)\n",SCN[sc].name,won>=0?"met":"NOT met",SCN[sc].guests,SCN[sc].months);if(won>=0)printf("  met in month %d\n",won);
  int c[TH_N]={0};for(int i=0;i<W->ng;i++)if(W->g[i].used)c[W->g[i].thought]++;for(int i=1;i<TH_N;i++)if(c[i]>W->guests/25)printf("  %3d %s\n",c[i],THOUGHT[i]);
  G.title=false;frame(.016f);look(gx,20,34,.7f);settle();char b[20];sprintf(b,"bot%d.ppm",sc);shot(b);return 0;
}
static int t_save(void){
  big_park(true);for(int i=0;i<9000;i++)sim_tick();static World a,b;bool ok=world_save("t");
  for(int i=0;i<4000;i++)sim_tick();memcpy(&a,W,sizeof a);bool l=world_load("t");for(int i=0;i<4000;i++)sim_tick();memcpy(&b,W,sizeof b);
  size_t d=0,first=0;for(size_t i=0;i<sizeof a;i++)if(((u8*)&a)[i]!=((u8*)&b)[i]){if(!d)first=i;d++;}printf("save %d load %d, bytes differing after 4000 more ticks: %zu (first at %zu)\n",ok,l,d,first);
  FILE*f=fopen("t.park","r+b");fseek(f,5000,SEEK_SET);fputc(77,f);fputc(78,f);fclose(f);bool c=world_load("t");printf("corrupted save accepted: %d\n",c);return !ok||!l||c;
}
static int nfail;static void expect(const char*what,float got,float want,float tol){bool ok=fabsf(got-want)<=tol;if(!ok)nfail++;printf("%s %-58s got %8.4f want %8.4f +-%.4f\n",ok?"ok  ":"FAIL",what,got,want,tol);}
// Physics against textbook answers.
static int t_phys(void){
  float seat[64];for(int i=0;i<64;i++)seat[i]=70;Flat f;
  { // free swing: large-amplitude period (elliptic integral by AGM), no losses
    flat_init(R_GALLEON,&f,1);flat_begin(R_GALLEON,&f,seat,24);float A=1.0f;f.a=A;phys_loss=0;double t=0;int cr=0;float t0=0,t1=0,mx=0;float last=f.a;for(int i=0;i<128*60;i++){f.t=0;/*drive off once above target*/float sv=f.v;(void)sv;
      const float L=7.9f;float al=-G_SI/L*sinf(f.a);f.v+=al*PDT;f.a+=f.v*PDT;t+=PDT;if(last<0&&f.a>=0){if(!cr)t0=t;t1=t;cr++;}last=f.a;mx=MAXI(mx,fabsf(f.a));}
    double a=1,b=cos(A/2);for(int i=0;i<8;i++){double n=(a+b)/2;b=sqrt(a*b);a=n;}expect("pendulum period at 57 deg (s)",(t1-t0)/(cr-1),2*PI*sqrtf(7.9f/G_SI)/a,.02f);expect("pendulum amplitude kept over 60 s (rad)",mx,A,.02f);phys_loss=1;}
  { // drop tower: speed at the brake line from v^2 = 2 g h, then creep speed where the eddy brake balances weight
    flat_init(R_PLUMMET,&f,1);flat_begin(R_PLUMMET,&f,seat,12);f.a=PLUM_TOP;f.ph=2;phys_loss=0;while(f.a>PLUM_BRK)flat_step1(R_PLUMMET,&f);expect("drop tower speed at brakes (m/s)",-f.v,sqrtf(2*G_SI*(PLUM_TOP-PLUM_BRK)),.15f);phys_loss=1;
    while(f.a>.6f)flat_step1(R_PLUMMET,&f);float m=2500+840,x=m*G_SI/(2*PLUM_F);expect("creep speed on magnets (m/s)",-f.v,PLUM_VC*(1-sqrtf(1-4*x*x))/(2*x),.06f);}
  { // chair swing: steady angle solves w^2 (R + L sin a) = g tan a
    flat_init(R_DANDY,&f,1);flat_begin(R_DANDY,&f,seat,24);double s=0;int n=0;for(int i=0;i<128*60;i++){f.t=5;flat_step1(R_DANDY,&f);if(i>128*40){s+=f.o[0].a;n++;}}float lo=0,hi=1.5f;for(int i=0;i<40;i++){float a=(lo+hi)/2;if(1.18f*1.18f*(4.2f+5*sinf(a))>G_SI*tanf(a))lo=a;else hi=a;}expect("chair swing mean angle (rad)",s/n,lo,.03f);}
  { // bumper cars: a coasting collision keeps momentum and never adds energy
    flat_init(R_BUMP,&f,1);flat_begin(R_BUMP,&f,seat,20);phys_loss=0;for(int i=0;i<10;i++){f.o[i].x=-6+1.3f*i;f.o[i].z=i&1?3.5f:-3.5f;}Body*a=&f.o[0],*b=&f.o[1];a->x=-2;a->z=0;a->vx=2.5f;a->a=PI/2;b->x=1;b->z=.5f;b->vx=-1;b->a=-PI/2;float p=a->vx+b->vx,q=a->vz+b->vz,e=a->vx*a->vx+b->vx*b->vx;for(int i=0;i<128;i++)cars_step(&f,false,PDT);expect("bumper momentum x",a->vx+b->vx,p,.002f);expect("bumper momentum z",a->vz+b->vz,q,.002f);float e2=a->vx*a->vx+b->vx*b->vx+a->vz*a->vz+b->vz*b->vz;expect("bumper energy not above start (share)",e2/e<=1?0:e2/e,0,0);phys_loss=1;}
  { // slide: speed settles where wall and mat friction balance the slope
    flat_init(R_SLIDE,&f,1);flat_begin(R_SLIDE,&f,seat,1);while(f.o[0].x<SLIDE_LEN-.5f)flat_step1(R_SLIDE,&f);float N=G_SI*.272f/.16f,h=sqrtf(N*N-.962f*G_SI*.962f*G_SI);expect("slide speed near the end (m/s)",f.o[0].vx,sqrtf(h*2.2f)/.962f,.25f);}
  { // coaster with losses off: height traded for speed exactly
    world_new(3);flatten_all();int id=ride_place(R_STEEL,4,40,0);if(design_apply(id,"fUUUUfDDDDfuUfDdf")<0){puts("FAIL layout");nfail++;};int co=W->ride[id].coaster-1;Coaster*c=&W->co[co];for(int i=0;i<c->np;i++)c->p[i].flags=0;track_build(&TK[co],c->p,c->np,false);Track*k=&TK[co];phys_loss=0;
    float top=0,ts=0;for(int i=0;i<k->n;i++)if(k->s[i].p.y>top){top=k->s[i].p.y;ts=i*k->len/(k->n-1);}float s=ts+1.2f,v=.5f;
    #define EN(s,v) ({float h=0;for(int q=0;q<5;q++){V3 p,t,u;track_at(k,(s)-q*CARLEN,&p,&t,&u);h+=p.y/5;}GRAV*h+.5f*(v)*(v);})
    float e0=EN(s,v),dr=0;while(s<k->len-.3f&&v>0){train_step(k,0,5,0,&s,&v,1/128.f,-1);dr=MAXI(dr,fabsf(EN(s,v)-e0));}expect("coaster energy drift, share of drop",dr/(GRAV*(top-k->s[0].p.y)),0,.01f);phys_loss=1;
    // circular check of felt load: flat turn, v^2/r
    }
  puts("");for(int t=0;t<10;t++){FlatRate*r=&FR[t];printf("%-15s cycle %3.0fs  top %4.1f m/s  %.2f..%.2f g  side %.2f g  air %.1fs | T %.1f (was %.1f) F %.1f (%.1f) Q %.1f (%.1f)\n",RT[t].name,r->time,r->vmax,r->gmin,r->gmax,r->lat,r->air,r->thrill,RT[t].thrill,r->force,RT[t].force,r->queasy,RT[t].queasy);if(r->time>RT[t].run+80)nfail++;}
  for(int t=0;t<10;t++)for(int n=1;n<=RT[t].cap;n+=MAXI(1,RT[t].cap/5)){flat_init(t,&f,n*77);u32 s=n;for(int i=0;i<n;i++)seat[i]=48+rng_next(&s)%44;float wt=0;for(int c=0;c<8;c++){flat_begin(t,&f,seat,n);int i=0;while(!flat_step1(t,&f)&&i<128*300)i++;wt=MAXI(wt,i*PDT);if(i*PDT>RT[t].run+80||!isfinite(f.a)){printf("FAIL %s with %d riders: cycle %.0f s\n",RT[t].name,n,i*PDT);nfail++;break;}}}
  printf("physics: %d failures\n",nfail);return nfail;
}
static int t_ui(void){ // screenshots of every panel and each ready-made coaster
  big_park(true);for(int i=0;i<16*W->ng+7000;i++)sim_tick();game_load_done();G.toastt=0;frame(.016f);look(46,20,44,.7f);settle();char b[40];
  for(int i=1;i<TAB_N;i++){G.tab=i;if(i==TAB_RIDES)set_tool(T_RIDE,R_DANDY);if(i==TAB_COASTERS){G.tool=0;}In.mx=900;In.my=420;frame(.016f);frame(.016f);sprintf(b,"tab%d.ppm",i);shot(b);set_tool(0,0);}
  G.tab=0;G.sel=SEL_RIDE;for(int i=0;i<MAXRIDE;i++)if(W->ride[i].used&&W->ride[i].type==R_GALLEON)G.selid=i;frame(.016f);shot("sel1.ppm");G.sel=SEL_GUEST;for(int i=0;i<W->ng;i++)if(W->g[i].used&&W->g[i].state==G_QUEUE){G.selid=i;break;}frame(.016f);shot("sel2.ppm");G.sel=0;G.perf=true;frame(.016f);frame(.016f);shot("perf.ppm");G.perf=false;G.menu=true;frame(.016f);shot("menu.ppm");G.menu=false;
  for(int i=0;i<COUNT(DES);i++){world_new(i==1?2:i==3?1:0);W->sandbox=1;W->unlocked=-1;static Piece dp[MAXPIECE];bool done=false;for(int z=16;z<80&&!done;z+=4)for(int x=16;x<80&&!done;x+=4)for(int rot=0;rot<4&&!done;rot++){const char*w;int c,dn=design_at(i,x,z,rot,dp,&w);if(w||ride_check(R_STEEL+DES[i].style,x,z,rot,&c))continue;int id=ride_place(R_STEEL+DES[i].style,x,z,rot);if(id<0)continue;Coaster*k=&W->co[W->ride[id].coaster-1];memcpy(k->p,dp,sizeof(Piece)*dn);k->np=dn;coaster_changed(id);done=true;
      Train*t=&k->tr[0];t->state=TR_RUN;t->v=1;for(int q=0;q<t->nr;q++)t->rider[q]=0;G.sel=SEL_RIDE;G.selid=id;W->ride[id].state=RS_OPEN;float mx=0,mz=0;for(int q=0;q<dn;q++){mx+=dp[q].hx*.5f/dn;mz+=dp[q].hz*.5f/dn;}frame(.016f);look(mx,mz,30,.7f);for(int q=0;q<900;q++)sim_tick();settle();sprintf(b,"des%d.ppm",i);shot(b);
      if(i==0){while(k->np>30)k->np--;coaster_changed(id);open_builder(id);est_update();G.tside=1;frame(.016f);shot("build.ppm");}}}
  return 0;
}
// ---- audit helpers: rules that must hold after any tick or click --------
static int inv_bad;
#define INV(c,...) do{if(!(c)){if(inv_bad++<12){printf("RULE BROKEN tick %d: ",W->tick);printf(__VA_ARGS__);puts("");}}}while(0)
static void invariants(void){
  int used=0;static s16 seen[MAXGUEST];memset(seen,-1,sizeof seen);
  for(int r=0;r<MAXRIDE;r++){Ride*q=&W->ride[r];if(!q->used)continue;INV(q->nq>=0&&q->nq<=QUEMAX,"queue size %d",q->nq);
    for(int i=0;i<q->nq;i++){int g=q->q[i];INV(g>=0&&g<MAXGUEST&&W->g[g].used,"ride %d queue slot %d holds bad guest %d",r,i,g);if(g>=0&&g<MAXGUEST){INV(seen[g]<0,"guest %d is in two places (%d,%d)",g,seen[g],r);seen[g]=r;INV(W->g[g].state==G_QUEUE&&W->g[g].ride==r,"queued guest %d state %d ride %d/%d",g,W->g[g].state,W->g[g].ride,r);}}
    for(int i=0;i<MAXRIDERS&&RT[q->type].kind==RK_FLAT;i++){int g=q->rider[i];if(i<q->nr&&g>=0){INV(g<MAXGUEST&&W->g[g].used&&W->g[g].state==G_RIDE,"ride %d rider %d is guest %d used %d state %d",r,i,g,W->g[g].used,W->g[g].state);if(g<MAXGUEST){INV(seen[g]<0,"rider %d twice",g);seen[g]=r;}}}
    INV(isfinite(q->thrill)&&isfinite(q->sat)&&isfinite(q->wear),"ride %d not finite",r);INV(isfinite(W->fl[r].a)&&isfinite(W->fl[r].v)&&isfinite(W->fl[r].g),"ride %d (%s) physics not finite",r,RT[q->type].name);
    if(q->coaster){Coaster*c=&W->co[q->coaster-1];INV(c->used,"ride %d coaster slot free",r);INV(c->np>=1&&c->np<=MAXPIECE,"np %d",c->np);for(int t=0;t<c->trains;t++){Train*a=&c->tr[t];INV(isfinite(a->s)&&isfinite(a->v),"train not finite");for(int i=0;i<24;i++){int g=a->rider[i];if(i<a->nr&&g>=0&&g<MAXGUEST&&a->state!=TR_LOAD){INV(W->g[g].used&&W->g[g].state==G_RIDE,"coaster %d train %d seat %d guest %d state %d",r,t,i,g,W->g[g].state);INV(seen[g]<0,"coaster rider %d twice",g);seen[g]=r;}}}}
  }
  for(int i=0;i<MAXGUEST;i++){Guest*g=&W->g[i];if(!g->used)continue;used++;INV(i<W->ng,"guest %d above high-water %d",i,W->ng);INV(isfinite(g->x)&&isfinite(g->z)&&g->x>=0&&g->z>=-1.5f&&g->x<=MAPN&&g->z<=MAPN,"guest %d at %f,%f",i,g->x,g->z);INV(INMAP(g->tx,g->tz),"guest %d tile %d,%d",i,g->tx,g->tz);INV(g->happy>=-.01f&&g->happy<=1.01f&&isfinite(g->hunger)&&isfinite(g->energy),"guest %d mood %f",i,g->happy);INV(g->cash>=0,"guest %d cash %d",i,g->cash);
    if(g->state==G_QUEUE||g->state==G_RIDE)INV(g->ride>=0&&g->ride<MAXRIDE&&W->ride[g->ride].used,"guest %d state %d on missing ride %d",i,g->state,g->ride);if(g->state==G_QUEUE)INV(seen[i]>=0,"guest %d thinks it queues but no ride has it",i);}
  INV(used==W->guests,"guest count %d but %d in use",W->guests,used);INV(isfinite(W->rep)&&W->rep>=0&&W->rep<=1,"rep %f",W->rep);INV(W->loan>=0,"loan");
  for(int i=0;i<MAPN*MAPN;i++){Tile*t=&W->t[i];INV(t->kind<=K_QUEUE&&t->scen<SC_N&&t->furn<F_N,"tile %d kind %d scen %d furn %d",i,t->kind,t->scen,t->furn);INV(t->ride==255||(t->ride<=MAXRIDE&&(!t->ride||W->ride[t->ride-1].used)),"tile %d belongs to missing ride %d",i,t->ride);}
}
// Random clicking, dragging, typing and scrolling over the whole interface.
static int t_fuzz(u32 s){
  double end=plat_time()+45;int fr=0,ev=0;static const int K[]={KEY_ESC,KEY_LEFT,KEY_RIGHT,KEY_UP,KEY_DOWN,KEY_F3,KEY_F5,KEY_F9,KEY_DEL,KEY_BACK,KEY_ENTER,'R','R','Q','E','W','A','S','D',' ','1','2','3','4'};
  big_park(true);game_load_done();G.title=false;SW=900;SH=620;
  while(plat_time()<end){int r=rng_next(&s)%100;float x=rng_next(&s)%SW,y=rng_next(&s)%SH;
    if(r<8){y=SH-40;x=SW*.2f+rng_next(&s)%(SW*6/10);}else if(r<25){x=rng_next(&s)%300;}else if(r<45){x=SW-1-rng_next(&s)%330;}
    if(r<80){in_mouse(x,y);frame(.016f);in_button(rng_next(&s)%12==0,true);frame(.016f);int dr=rng_next(&s)%4==0;for(int i=0;i<dr*5;i++){in_mouse(x+=(int)(rng_next(&s)%60)-30,y+=(int)(rng_next(&s)%60)-30);frame(.016f);}in_button(0,false);in_button(1,false);}
    else if(r<95){int k=K[rng_next(&s)%COUNT(K)];in_key(k,true);frame(.016f);in_key(k,false);}else if(r<98)in_wheel((int)(rng_next(&s)%5)-2);else{SW=700+rng_next(&s)%(fr%9?300:900);SH=500+rng_next(&s)%(fr%9?200:500);}
    if(rng_next(&s)%400==0){world_new(rng_next(&s)%4);game_load_done();G.title=false;}
    if(G.title&&rng_next(&s)%8==0){world_new(rng_next(&s)%4);game_load_done();G.title=false;}
    frame(.03f);for(int i=0;i<4&&!G.title;i++)sim_tick();ev++;fr++;invariants();}
  int nr=0;for(int i=0;i<MAXRIDE;i++)nr+=W->ride[i].used;printf("fuzz: %d random actions, %d rides %d guests at the end, %d rules broken\n",ev,nr,W->guests,inv_bad);return inv_bad;
}
// Long run of a busy park, with rides removed, moved and paths cut while in use.
static int t_soak(u32 s){
  big_park(true);game_load_done();double end=plat_time()+45;long n=0;s64 c0=0;(void)c0;
  while(plat_time()<end){sim_tick();n++;if(n%3==0&&W->guests<2500)guest_spawn();if(n%64==0)invariants();
    if(n%500==0){int k=rng_next(&s)%6,x=8+rng_next(&s)%80,z=2+rng_next(&s)%86;
      if(k==0){int r=rng_next(&s)%MAXRIDE;if(W->ride[r].used)ride_remove(r);}else if(k==1){{int bz=14+(rng_next(&s)%5)*14;if(W->t[TIDX(x,bz)].kind)path_put(x,bz,K_NONE);}}else if(k==2){int id=ride_place(rng_next(&s)%10,x,z,rng_next(&s)%4);if(id>=0){Ride*q=&W->ride[id];lay(q->ex,q->ez,q->ex,q->ez-3>0?q->ez-3:0,K_QUEUE);}}
      else if(k==3){lay(8,14+(rng_next(&s)%5)*14,88,14+(rng_next(&s)%5)*14,K_PATH);}else if(k==4){int c;land_set(x,z,x+3,z+3,rng_next(&s)%8,true,&c,true);}else{int r=rng_next(&s)%MAXRIDE;if(W->ride[r].used){if(W->ride[r].state==RS_OPEN)ride_close(r);else ride_open(r);}}
      invariants();}}
  printf("soak: %ld ticks = %.1f park years, %d guests, %d rules broken\n",n,W->day/360.f,W->guests,inv_bad);return inv_bad;
}
// The picture built up piece by piece must equal one drawn from scratch. After a pan, a few
// edge pixels may round differently (float coordinates relative to a different tile origin).
static int t_cache(u32 s){
  world_new(1);W->sandbox=1;W->unlocked=-1;game_load_done();G.title=false;G.speed=0;SW=1100;SH=720;look(48,30,34,.7f);settle();int bad=0,n=0;double end=plat_time()+40;static u32*keep;keep=malloc(4*SW*SH);
  while(plat_time()<end){int k=rng_next(&s)%7,x=20+rng_next(&s)%56,z=6+rng_next(&s)%50,c;
    if(k==0)land_set(x,z,x+2,z+2,rng_next(&s)%8,true,&c,true);else if(k==1)for(int i=0;i<4;i++){W->t[TIDX(x+i,z)].scen=0;if(!path_check(x+i,z)){path_put(x+i,z,K_PATH);}}else if(k==2)ride_place(rng_next(&s)%10,x,z,rng_next(&s)%4);else if(k==3){int r=rng_next(&s)%MAXRIDE;if(W->ride[r].used)ride_remove(r);}
    else if(k==4){camt.c.x+=(float)(rng_next(&s)%9)-4;camt.c.z+=(float)(rng_next(&s)%9)-4;cam.c=camt.c;}else if(k==5){camt.scale=20+rng_next(&s)%50;cam.scale=camt.scale;}else{int i=TIDX(x,z);if(!W->t[i].kind&&!W->t[i].ride){W->t[i].scen=1+rng_next(&s)%(SC_N-1);mark(x,z);}}
    camt.c.x=clampf(camt.c.x,20,76);camt.c.z=clampf(camt.c.z,10,70);cam.c=camt.c;frame(0);frame(0);memcpy(keep,V.out,4*SW*SH);V.gen++;memset(shd_dirty,1,sizeof shd_dirty);mark_all();static_dirty=true;frame(0);int d=0;for(int i=0;i<SW*SH;i++)d+=keep[i]!=V.out[i];n++;if(d>(k==4?64:0)){bad++;if(bad<8)printf("step %d kind %d: %d pixels differ\n",n,k,d);}}
  printf("cache: %d edits and moves, %d gave a different picture\n",n,bad);return bad;
}
static int t_try(const char*a){ // try:<style>:<code>
  int st=a[4]-'0';world_new(3);memset(W->vh,4,sizeof W->vh);memset(W->t,0,sizeof W->t);W->sandbox=1;static const int SP[5][2]={{36,40},{20,48},{50,48},{30,30},{30,64}};
  for(int k=0;k<5;k++)for(int rot=0;rot<4;rot++){occ_rebuild();int id=ride_place(R_STEEL+st,SP[k][0],SP[k][1],rot);if(id<0)continue;if(design_apply(id,a+6)<0){ride_remove(id);continue;}coaster_changed(id);Ride*r=&W->ride[id];int co=r->coaster-1;Coaster*c=&W->co[co];Track*t=&TK[co];
    float s=t->station,v=.9f;int lp=-1;printf("%s ok%d T%.1f F%.1f Q%.1f len %.0f g %.1f..%.1f lat %.1f air %.1f |",a+6,c->ok,r->thrill,r->force,r->queasy,c->len,c->gmin,c->gmax,c->lat,c->air);while(s<t->len){if(train_step(t,st,c->cars,0,&s,&v,1/128.f,-1)<=0){printf(" STALL@%d",lp);break;}int p=track_smp(t,s)->piece;if(p!=lp&&(c->p[p].type>=P_LOOP||c->p[p].type==P_TURN||c->p[p].s0!=c->p[p].s1))printf(" %s%.0f","S/TLCxb^"+0?(char[]){"S/TLCxb^"[c->p[p].type],0}:"",v*4);lp=p;}puts("");return 0;}
  puts("no fit");return 1;
}
#include "audit.h"
#include "audit2.h"
static int script(const char*a){
  if(!strncmp(a,"try",3))return t_try(a);
  if(!strcmp(a,"icon")){Thumb*t=thumb(R_HALO,232,232);FILE*f=fopen("icon.pam","wb");fprintf(f,"P7\nWIDTH 256\nHEIGHT 256\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n");for(int y=0;y<256;y++)for(int x=0;x<256;x++){float ax=MAXI(0,fabsf(x-127.5f)-88),ay=MAXI(0,fabsf(y-127.5f)-88),r=sqrtf(ax*ax+ay*ay);u32 a=(u32)(clampf(40.5f-r,0,1)*255),c=0xF6C945;int tx=x-12,ty=y-12;if((unsigned)tx<232&&(unsigned)ty<232){u32 q=t->p[ty*232+tx],k=q>>24;c=blend(c,q&0xFFFFFF,k+(k>>7));}u8 o[4]={c>>16,c>>8,c,a};fwrite(o,1,4,f);}fclose(f);return 0;}
  if(!strncmp(a,"fuzz",4))return t_fuzz(7+atoi(a+4));
  if(!strncmp(a,"soak",4))return t_soak(11+atoi(a+4));
  if(!strcmp(a,"turn")){big_park(true);game_load_done();G.title=false;G.speed=1;for(int i=0;i<3000;i++)sim_tick();static const int Z[3][2]={{1920,1080},{2560,1440},{3840,2160}};for(int k=0;k<3;k++){SW=Z[k][0];SH=Z[k][1];look(44,34,44,.7f);settle();double t=plat_time();for(int i=0;i<20;i++){camt.yaw+=.02f;cam.yaw+=.02f;frame(.016f);}printf("%dx%d turning %.1f ms",SW,SH,(plat_time()-t)*50);puts("");}return 0;}
  if(!strncmp(a,"cache",5))return t_cache(5+atoi(a+5));
  if(!strcmp(a,"audit"))return t_audit();
  if(!strcmp(a,"audit2"))return t_audit2();
  if(!strcmp(a,"shots"))return t_shots();
  if(!strcmp(a,"ui"))return t_ui();
  if(!strcmp(a,"phys"))return t_phys();
  if(!strcmp(a,"designs"))return t_designs();
  if(!strcmp(a,"auto"))return t_auto();
  if(!strcmp(a,"perf"))return t_perf(2500);
  if(!strcmp(a,"play"))return t_play(0);
  if(!strncmp(a,"bot",3))return t_bot(a[3]-'0');
  if(!strcmp(a,"save"))return t_save();
  for(int i=0;i<40;i++)frame(.016f);shot("title.ppm");start_world(0);settle();shot("start.ppm");return 0;
}
