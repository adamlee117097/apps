// Interface. Immediate mode: each frame draws the panels and reads clicks as it goes.
static void topbar(void){
  const Font*b=font_get(0,16),*s=font_get(0,13),*t=font_get(1,22);int h=PX(44),x=PX(12),y=PX(10);char m[64];
  int d=W->day,mo=d/30;snprintf(m,sizeof m,"%s %d, year %d",MON[mo%12],d%30+1,mo/12+1);
  const char*cs=W->sandbox?"Unlimited":money(W->cash);char gs[24];snprintf(gs,sizeof gs,"%d",W->guests);char rs[24];snprintf(rs,sizeof rs,"%d%%",(int)(W->rep*100+.5f));
  static const char*WN[3]={"Clear","Cloudy","Rain"};
  struct{const char*l,*v;u32 c;int w;}f[5]={{"Cash",cs,W->cash<0?C_COR:C_YEL,0},{"Guests",gs,C_TXT,0},{"Reputation",rs,W->rep<.4f?C_COR:C_TXT,0},{"Date",m,C_TXT,0},{"Weather",WN[W->weather],C_TXT,0}};
  int tw=0;for(int i=0;i<5;i++){f[i].w=MAXI(MAXI(text_w(b,f[i].v),text_w(s,f[i].l)),PX(i==0?84:i==1?48:i==4?56:60))+PX(20);tw+=f[i].w;}
  panel(x,y,tw+PX(8),h);int X=x+PX(14);for(int i=0;i<5;i++){text(s,X,y+PX(5),f[i].l,C_DIM);text(b,X,y+PX(20),f[i].v,f[i].c);
    if(i&&i<5)fill(X-PX(10),y+PX(9),1,h-PX(18),C_LINE,256);X+=f[i].w;}
  if(over(x,y,f[0].w,h)){tip="Click for the ledger";if(click(x,y,f[0].w,h))G.tab=G.tab==TAB_LEDGER?0:TAB_LEDGER;}
  // speed and menu, top right
  static const char*SN[5]={"Pause","1x","2x","4x","8x"};int bw=PX(46),W5=bw*5+PX(64)+PX(28);x=fbw-W5-PX(12);panel(x,y,W5,h);
  for(int i=0;i<5;i++){int v=i?1<<(i-1):0;if(button(x+PX(8)+i*(bw+PX(2)),y+PX(8),bw,h-PX(16),SN[i],G.speed==v?B_ON:B_NORM))G.speed=v;}
  if(button(x+PX(8)+5*(bw+PX(2))+PX(4),y+PX(8),PX(60),h-PX(16),"Menu",B_NORM))G.menu=true;
  (void)t;
}
static const struct{const char*name;int th;}TABS[TAB_N]={{"",0},{"Paths",TN_PATH},{"Rides",R_GALLOP},{"Coasters",R_STEEL},{"Stalls",S_FROST},{"Scenery",TN_SCEN+SC_OAK},{"Land",TN_UP},{"Staff",TN_STAFF+1},{"Ledger",TN_LEDGER},{"Park",TN_PARK}};
static void toolbar(void){
  int bw=PX(74),bh=PX(70),n=TAB_N,w=n*(bw+PX(4))+PX(12),x=(fbw-w)/2,y=fbh-bh-PX(22);panel(x,y,w,bh+PX(12));const Font*f=font_get(0,13);
  for(int i=1;i<=n;i++){int X=x+PX(8)+(i-1)*(bw+PX(4)),Y=y+PX(6);bool doz=i==n,on=doz?G.tool==T_DOZE:G.tab==i,hv=over(X,Y,bw,bh);
    round_rect(X,Y,bw,bh,PX(8),on?C_YEL:hv?C_BG3:C_BG2,256);draw_thumb(doz?TN_DOZE:TABS[i].th,X+PX(9),Y+PX(2),bw-PX(18),bh-PX(20),256);const char*s=doz?"Bulldoze":TABS[i].name;text(f,X+(bw-text_w(f,s))/2,Y+bh-f->line-PX(1),s,on?C_INK:C_TXT);
    if(click(X,Y,bw,bh)){if(doz){G.tab=0;set_tool(G.tool==T_DOZE?0:T_DOZE,0);}else{G.tab=on?0:i;G.scroll=0;set_tool(0,0);G.sel=0;}}}
}
static bool card(int x,int y,int w,int h,int th,const char*name,const char*sub,bool on,bool dim){
  bool hv=over(x,y,w,h);round_rect(x,y,w,h,PX(8),on?C_YEL:hv?C_BG3:C_BG2,256);draw_thumb(th,x+PX(6),y+PX(4),w-PX(12),h-PX(40),dim?90:256);
  const Font*f=font_get(0,13);text(f,x+(w-text_w(f,name))/2,y+h-PX(37),name,on?C_INK:dim?C_DIM:C_TXT);text(f,x+(w-text_w(f,sub))/2,y+h-PX(20),sub,on?C_INK:C_DIM);return click(x,y,w,h);
}
static int pbegin(const char*title,int w,int h){int x=PX(12),y=PX(66);panel(x,y,w,h);text(font_get(1,24),x+PX(14),y+PX(8),title,C_TXT);
  if(button(x+w-PX(36),y+PX(10),PX(26),PX(26),"X",B_NORM)){G.tab=0;if(G.tool!=T_TRACK)set_tool(0,0);}return y+PX(44);}
static void catalogue(void){
  int w=PX(356),x=PX(12);const Font*f=font_get(0,14);char b[160];
  if(G.tab==TAB_PATHS){
    int y=pbegin("Paths",w,PX(330));int cw=PX(104),ch=PX(112);
    static const struct{int th,tool,arg;const char*n;}I[5]={{TN_PATH,T_PATH,0,"Path"},{TN_QUEUE,T_QUEUE,0,"Queue line"},{TN_FURN+F_BENCH,T_FURN,F_BENCH,"Bench"},{TN_FURN+F_BIN,T_FURN,F_BIN,"Litter bin"},{TN_FURN+F_LAMP,T_FURN,F_LAMP,"Lamp"}};
    for(int i=0;i<5;i++){bool on=G.tool==I[i].tool&&(I[i].tool!=T_FURN||G.toolarg==I[i].arg);if(card(x+PX(14)+(i%3)*(cw+PX(6)),y+(i/3)*(ch+PX(6)),cw,ch,I[i].th,I[i].n,i==0?"$10":i==1?"$12":money(FURN[I[i].arg].cost),on,false))set_tool(on?0:I[i].tool,I[i].arg);}
    text_wrap(f,x+PX(14),y+PX(240),w-PX(28),"Click and drag to lay a path. It follows the ground by itself.",C_DIM);
  }else if(G.tab==TAB_RIDES||G.tab==TAB_STALLS){
    int kind=G.tab==TAB_RIDES?RK_FLAT:RK_STALL,n=0;for(int i=0;i<R_N;i++)if(RT[i].kind==kind)n++;
    int cw=PX(104),ch=PX(112),rows=(n+2)/3;int info=PX(96);int y=pbegin(kind==RK_FLAT?"Rides":"Stalls",w,PX(52)+rows*(ch+PX(6))+info);int k=0,hov=-1;
    for(int i=0;i<R_N;i++)if(RT[i].kind==kind){bool ul=W->unlocked>>i&1,on=G.tool==T_RIDE&&G.toolarg==i;int X=x+PX(14)+(k%3)*(cw+PX(6)),Y=y+(k/3)*(ch+PX(6));k++;
      if(card(X,Y,cw,ch,i,RT[i].name,ul?money(RT[i].cost*(kind==RK_STALL?2:BUILDMUL)):"In the workshop",on,!ul)){if(ul){set_tool(on?0:T_RIDE,i);G.design=0;}else toast(0,"Still being designed. Fund the workshop in Park");}
      if(over(X,Y,cw,ch))hov=i;}
    if(hov<0&&G.tool==T_RIDE)hov=G.toolarg;
    int Y=y+rows*(ch+PX(6))+PX(2);
    if(hov>=0){Y=text_wrap(f,x+PX(14),Y,w-PX(28),RT[hov].desc,C_TXT);if(kind==RK_FLAT){snprintf(b,sizeof b,"Thrill %.1f   Force %.1f   Queasy %.1f   %dx%d",FR[hov].thrill,FR[hov].force,FR[hov].queasy,RT[hov].w,RT[hov].d);text(f,x+PX(14),Y+PX(3),b,C_YEL);Y+=PX(20);}text(f,x+PX(14),Y+PX(3),"R turns it. Right-click cancels.",C_DIM);}
    else text_wrap(f,x+PX(14),Y,w-PX(28),kind==RK_FLAT?"Pick a ride. The land is levelled for you.":"Stalls need a path right in front.",C_DIM);
  }else if(G.tab==TAB_COASTERS){
    static int st=1;int cw=PX(104),ch=PX(112);int y=pbegin("Coasters",w,PX(st==2?372:414));if(!(W->unlocked>>(R_STEEL+st)&1))st=1;
    for(int i=0;i<3;i++){int t=R_STEEL+i;bool ul=W->unlocked>>t&1;if(card(x+PX(14)+i*(cw+PX(6)),y,cw,ch,t,RT[t].name,ul?"Pick a type":"In the workshop",st==i,!ul)){if(ul){st=i;set_tool(0,0);}else toast(0,"Still being designed. Fund the workshop in Park");}}
    y+=ch+PX(8);y=text_wrap(f,x+PX(14),y,w-PX(28),RT[R_STEEL+st].desc,C_TXT)+PX(8);
    bool on=G.tool==T_RIDE&&G.toolarg==R_STEEL+st&&G.design==0;
    if(button(x+PX(14),y,w-PX(28),PX(40),"Design my own",on?B_ON:B_GO)){set_tool(on?0:T_RIDE,R_STEEL+st);G.design=0;}
    y+=PX(50);text(font_get(0,16),x+PX(14),y,"Ready-made layouts",C_TXT);y+=PX(26);
    for(int i=0;i<COUNT(DES);i++)if(DES[i].style==st){on=G.tool==T_RIDE&&G.design==i+1;if(button(x+PX(14),y,w-PX(28),PX(36),DES[i].name,on?B_ON:B_NORM)){set_tool(on?0:T_RIDE,R_STEEL+st);G.design=i+1;}y+=PX(42);}
    text_wrap(f,x+PX(14),y+PX(4),w-PX(28),"Place the station first. Its two booths are the way in and the way out. R turns it.",C_DIM);
  }else if(G.tab==TAB_SCENERY){
    int cw=PX(78),ch=PX(98);int y=pbegin("Scenery",w,PX(400));for(int i=1;i<SC_N;i++){int k=i-1;bool on=G.tool==T_SCEN&&G.toolarg==i;if(card(x+PX(14)+(k%4)*(cw+PX(5)),y+(k/4)*(ch+PX(6)),cw,ch,TN_SCEN+i,SCEN[i].name,money(SCEN[i].cost),on,false))set_tool(on?0:T_SCEN,i);}
    text_wrap(f,x+PX(14),y+PX(318),w-PX(28),"Hold and drag to plant. Pretty surroundings lift moods and ride thrill.",C_DIM);
  }else if(G.tab==TAB_LAND){
    int cw=PX(104),ch=PX(112);int y=pbegin("Land",w,PX(290));static const char*N[3]={"Raise","Lower","Level"};for(int i=0;i<3;i++){bool on=G.tool==T_RAISE+i;if(card(x+PX(14)+i*(cw+PX(6)),y,cw,ch,TN_UP+i,N[i],"$9 a corner",on,false))set_tool(on?0:T_RAISE+i,0);}
    y+=ch+PX(12);text(f,x+PX(14),y+PX(6),"Brush size",C_TXT);for(int i=0;i<4;i++){static const int B[4]={1,2,4,7};char c[4];snprintf(c,4,"%d",B[i]);if(button(x+PX(110)+i*PX(56),y,PX(50),PX(30),c,G.brush==B[i]?B_ON:B_NORM))G.brush=B[i];}
    text_wrap(f,x+PX(14),y+PX(44),w-PX(28),"Level: press on the height you want, then drag.",C_DIM);
  }else if(G.tab==TAB_STAFF){
    int cw=PX(104),ch=PX(112);int cnt[3]={0};for(int i=0;i<MAXSTAFF;i++)if(W->st[i].used)cnt[W->st[i].type]++;int y=pbegin("Staff",w,PX(320));
    for(int i=0;i<3;i++){bool on=G.tool==T_STAFF&&G.toolarg==i;snprintf(b,sizeof b,"%s a month",money(WAGE[i]/4));if(card(x+PX(14)+i*(cw+PX(6)),y,cw,ch,TN_STAFF+i,STAFFN[i],b,on,false))set_tool(on?0:T_STAFF,i);snprintf(b,sizeof b,"%d hired",cnt[i]);text(f,x+PX(14)+i*(cw+PX(6))+(cw-text_w(f,b))/2,y+ch+PX(4),b,C_YEL);}
    text_wrap(f,x+PX(14),y+ch+PX(34),w-PX(28),"Pick a job, then click a path. Sweepers clean, mechanics repair rides, entertainers cheer up crowds.",C_DIM);
  }else if(G.tab==TAB_LEDGER){
    static const char*N[L_N]={"Gate","Ride tickets","Stalls","Building","Land and paths","Ride upkeep","Wages","Stock","Loan and workshop"};
    int W2=PX(520),y=pbegin("Ledger",W2,PX(510));text(f,x+PX(230),y,"This month",C_DIM);text(f,x+PX(330),y,"Last month",C_DIM);text(f,x+PX(434),y,"Year",C_DIM);y+=PX(22);s64 T[3]={0};
    for(int i=0;i<L_N;i++){s64 v[3]={W->led[0][i],W->led[1][i],0};for(int k=0;k<12;k++)v[2]+=W->led[k][i];if(i&1)fill(x+PX(8),y-PX(1),W2-PX(16),PX(21),C_BG2,256);text(f,x+PX(16),y,N[i],C_TXT);for(int k=0;k<3;k++){T[k]+=v[k];const char*m=money(v[k]/100*100);text(f,x+PX(306)+k*PX(102)-text_w(f,m),y,m,v[k]<0?C_COR:v[k]>0?C_GRN:C_DIM);}y+=PX(21);}
    fill(x+PX(14),y+PX(2),W2-PX(28),1,C_LINE,256);y+=PX(6);text(f,x+PX(16),y,"Total",C_TXT);for(int k=0;k<3;k++){const char*m=money(T[k]/100*100);text(f,x+PX(306)+k*PX(102)-text_w(f,m),y,m,T[k]<0?C_COR:C_GRN);}y+=PX(32);
    static const char*GN[4]={"Cash","Guests","Reputation","Park value"};for(int i=0;i<4;i++)if(button(x+PX(14)+i*PX(124),y,PX(118),PX(28),GN[i],G.ledpage==i?B_ON:B_NORM))G.ledpage=i;
    y+=PX(36);int gx=x+PX(14),gw=W2-PX(28),gh=PX(150);round_rect(gx,y,gw,gh,PX(6),C_BG2,256);float*a=G.ledpage==0?W->hcash:G.ledpage==1?W->hguest:G.ledpage==2?W->hrep:W->hval;int n=MINI(W->month,HIST);
    float now=G.ledpage==0?W->cash/100.f:G.ledpage==1?W->guests:G.ledpage==2?W->rep*100:a[0],hi=MAXI(now,1),lo=MINI(now,0);for(int i=0;i<n;i++){hi=MAXI(hi,a[i]);lo=MINI(lo,a[i]);}
    if(n<1)text(f,gx+PX(12),y+PX(12),"The first month is still being written.",C_DIM);
    else{int bw=MAXI(PX(3),(gw-PX(20))/MAXI(12,n+1));int z=y+gh-PX(10)-(int)((0-lo)/(hi-lo)*(gh-PX(34)));for(int i=0;i<=n;i++){float v=i==n?now:a[n-1-i];int q=y+gh-PX(10)-(int)((v-lo)/(hi-lo)*(gh-PX(34)));fill(gx+PX(10)+i*bw,MINI(q,z),bw-PX(2),MAXI(1,abs(q-z)),i==n?C_YEL:v<0?C_COR:0x6FA8C9,256);}
      snprintf(b,sizeof b,"Peak %s%s",G.ledpage==0||G.ledpage==3?money((s64)hi*100):"",G.ledpage==1||G.ledpage==2?"":"");if(G.ledpage==1)snprintf(b,sizeof b,"Peak %d",(int)hi);if(G.ledpage==2)snprintf(b,sizeof b,"Peak %d%%",(int)hi);text(f,gx+PX(10),y+PX(4),b,C_DIM);}
  }else if(G.tab==TAB_PARK){
    const Scn*s=&SCN[W->scenario];int y=pbegin(s->name,w,PX(W->sandbox?330:540));int X=x+PX(14),R=x+w-PX(14);
    if(s->months){snprintf(b,sizeof b,"Goal: %d guests at %d%% reputation, three month ends in a row, by %s, year %d.",s->guests,(int)(s->rep*100),MON[(s->months+2)%12],(s->months+2)/12+1);y=text_wrap(f,X,y,w-PX(28),b,W->goal_state==1?C_GRN:C_TXT)+PX(4);bar(X,y,w-PX(28),PX(10),(float)W->guests/s->guests,C_YEL);y+=PX(15);bar(X,y,w-PX(28),PX(10),W->rep/s->rep,C_GRN);y+=PX(20);}else y=text_wrap(f,X,y,w-PX(28),s->blurb,C_TXT)+PX(8);
    #define ROW(label,val,A,B) text(f,X,y+PX(6),label,C_TXT);text(f,R-PX(70)-text_w(f,val),y+PX(6),val,C_YEL);bool A=button(R-PX(62),y,PX(29),PX(28),"-",B_NORM),B=button(R-PX(30),y,PX(29),PX(28),"+",B_NORM);y+=PX(34);
    {ROW("Gate price",W->gatefee?money(W->gatefee):"Free",a,c)if(a)W->gatefee=MAXI(0,W->gatefee-50);if(c)W->gatefee=MINI(10000,W->gatefee+50);}
    if(!W->sandbox){ROW("Bank loan",money(W->loan),a,c)if(a&&W->loan>0){s64 q=MINI(100000,W->loan);if(W->cash>=q){W->loan-=q;W->cash-=q;}else toast(0,"Not enough cash to pay that back");}if(c){if(W->loan<W->loanmax){W->loan+=100000;W->cash+=100000;}else toast(0,"The bank says that is plenty");}}
    int nu=next_unlock();if(nu>=0){static const char*RL[4]={"Off","Low","Medium","High"};ROW("Workshop funding",RL[W->rlevel],a,c)if(a)W->rlevel=MAXI(0,W->rlevel-1);if(c)W->rlevel=MINI(3,W->rlevel+1);snprintf(b,sizeof b,"Next design: %s",RT[nu].name);text(f,X,y,b,C_DIM);y+=PX(20);bar(X,y,w-PX(28),PX(8),W->research,0x6FA8C9);y+=PX(18);}
    snprintf(b,sizeof b,W->adtimer?"Adverts running (%d days left)":"Run adverts for a month ($400)",W->adtimer);if(button(X,y,w-PX(28),PX(32),b,W->adtimer?B_OFF:B_NORM)){if(can_pay(40000)){pay(40000,L_LOAN);W->adtimer=30;}else toast(0,"Not enough money");}y+=PX(44);
    text(font_get(0,16),X,y,"What guests are thinking",C_TXT);y+=PX(24);
    static int top[6],tn;static float rt;rt-=G.speed?1:1;if(rt<=0){rt=40;int c[TH_N]={0};for(int i=0;i<W->ng;i++)if(W->g[i].used&&W->g[i].thought&&W->g[i].ttime<90)c[W->g[i].thought]++;tn=0;for(int k=0;k<6;k++){int m=0;for(int j=1;j<TH_N;j++)if(c[j]>c[m])m=j;if(!m||!c[m])break;top[tn++]=m|(c[m]<<8);c[m]=0;}}
    if(!tn)text(f,X,y,"Nothing much yet.",C_DIM);
    for(int i=0;i<tn;i++){int m=top[i]&255;char q[96],o[96];snprintf(q,sizeof q,THOUGHT[m],"a ride");snprintf(o,sizeof o,"%d  %s",top[i]>>8,q);text(f,X,y,o,THGOOD[m]<0?C_COR:THGOOD[m]>0?C_GRN:C_TXT);y+=PX(20);}
  }
}
static void inspector(void){
  if(!G.sel)return;
  int w=PX(330),x=fbw-w-PX(12),y=PX(66);const Font*f=font_get(0,14);char b[160];int X=x+PX(14),R=x+w-PX(14);
  if(G.sel==SEL_RIDE){
    Ride*r=&W->ride[G.selid];if(!r->used){G.sel=0;return;}const RideType*T=&RT[r->type];bool st=T->kind==RK_STALL;Coaster*c=r->coaster?&W->co[r->coaster-1]:0;int h=PX(st?272:!c?492:c->ok?572:326);panel(x,y,w,h);
    const Font*tf=font_get(1,24);text(tf,X,y+PX(8),r->name,C_TXT);if(button(x+w-PX(36),y+PX(10),PX(26),PX(26),"X",B_NORM)){G.sel=0;return;}y+=PX(44);
    const char*why=ride_can_open(G.selid);const char*ss=r->state==RS_BROKEN?"Broken down: waiting for a mechanic":r->state==RS_OPEN?why?why:"Open":why?why:r->broken?"Closed. Open it so a mechanic can repair it":"Closed, ready to open";y=text_wrap(f,X,y,w-PX(28),ss,r->state==RS_OPEN&&!why?C_GRN:r->state==RS_BROKEN||why?C_COR:C_YEL)+PX(8);
    if(r->state==RS_CLOSED){if(button(X,y,w-PX(28),PX(38),"Open",why?B_OFF:B_GO)){ride_open(G.selid);sfx(SFX_BELL,.7f);}}else if(button(X,y,w-PX(28),PX(38),"Close",B_NORM))ride_close(G.selid);
    y+=PX(48);
    {float v=st?fair_stall(r->type):fair_value(r);ROW(r->type==S_LOO?"Charge":"Price",r->price?money(r->price):"Free",a,c2)if(a)r->price=MAXI(0,r->price-(In.key[KEY_SHIFT]?100:10));if(c2)r->price=MINI(3000,r->price+(In.key[KEY_SHIFT]?100:10));
      if(st||!c||c->ok){snprintf(b,sizeof b,"Guests think %s is about right",money((s64)(v/10)*10));text(f,X,y-PX(4),b,r->price>v*1.15f?C_COR:C_DIM);y+=PX(24);}}
    if(!st&&(!c||c->ok)){struct{const char*n;float v,m;u32 c;}q[3]={{"Thrill",r->thrill,10,C_YEL},{"Force",r->force,10,C_COR},{"Queasy",r->queasy,10,0x9CC95A}};for(int i=0;i<3;i++){text(f,X,y,q[i].n,C_TXT);bar(X+PX(70),y+PX(4),w-PX(150),PX(10),q[i].v/q[i].m,q[i].c);snprintf(b,sizeof b,"%.1f",q[i].v);text(f,R-text_w(f,b),y,b,C_TXT);y+=PX(21);}y+=PX(4);}
    #define KV(k,...) do{text(f,X,y,k,C_DIM);snprintf(b,sizeof b,__VA_ARGS__);text(f,R-text_w(f,b),y,b,C_TXT);y+=PX(20);}while(0)
    KV(st?"Served this month":"Riders this month","%d",r->mriders);if(!st)KV("In the queue","%d of %d",r->nq,qcap(G.selid));KV("Earned so far","%s",money(r->income/100*100));if(!st)KV("Satisfaction","%d%%",(int)(r->sat*100));
    if(!st&&!c){const FlatRate*q=&FR[r->type];KV("Top speed","%d km/h",(int)(q->vmax*3.6f+.5f));KV("Forces","%.1f g to %.1f g",q->gmin,q->gmax);KV("Riders feel now","%.1f g",r->run?W->fl[G.selid].g:1.0f);}
    if(c&&c->ok){Train*q=&c->tr[0];float a=1,l=0;if(q->v>0){float s=q->s-1;if(s<0)s+=TK[r->coaster-1].len;gforce(&TK[r->coaster-1],s,q->v,&a,&l);}KV("Train now","%d km/h, %.1f g",(int)(q->v*MPT*3.6f),a);}
    if(c){if(c->ok){KV("Top speed","%d km/h",(int)(c->vmax*3.6f));KV("Biggest drop","%d m",(int)c->drop);KV("Forces","%.1f g to %.1f g",c->gmin,c->gmax);KV("Airtime","%.1f s",c->air);KV("Length","%d m",(int)c->len);
        int mx=MINI(MAXTRAIN,MAXI(1,TK[r->coaster-1].nhold-1));snprintf(b,sizeof b,"%d of %d",c->trains,mx);char tb[16];snprintf(tb,16,"%s",b);ROW("Trains",tb,a,c2)if((a&&c->trains>1)||(c2&&c->trains<mx)){ride_eject(G.selid);c->trains+=c2?1:-1;coaster_reset_trains(r->coaster-1);}else if(c2)toast(0,"Add a block brake to run another train safely");}
      static const u32 PAL[12]={0xE4513B,0x34405E,0xF6D257,0xF2EBDD,0x9A6A3C,0x8E2F2F,0x4AA96C,0x35B6D6,0x6C5BA7,0xF29CB7,0x2F8F8B,0x3A3F4A};static const char*CN[3]={"Rail","Spine","Supports"};
      for(int i=0,j=0;i<3;i++){if(i==1&&c->style==1)continue;int bx=X+j++*PX(100);round_rect(bx,y,PX(94),PX(26),PX(6),PAL[r->col[i]%12],256);u32 q=PAL[r->col[i]%12];int lum=((q>>16)&255)+((q>>8)&255)*2+(q&255);text(f,bx+(PX(94)-text_w(f,CN[i]))/2,y+PX(4),CN[i],lum>560?C_INK:C_TXT);if(click(bx,y,PX(94),PX(26))){r->col[i]=(r->col[i]+1)%12;rides_dirty=static_dirty=true;}}y+=PX(34);
      if(button(X,y,(w-PX(34))/2,PX(32),"Edit track",B_NORM)){if(r->state!=RS_CLOSED)ride_close(G.selid);int id=G.selid;open_builder(id);est_update();return;}
      if(button(X+(w-PX(34))/2+PX(6),y,(w-PX(34))/2,PX(32),"Remove",B_BAD))G.confirm=G.selid+1;
    }else{y+=PX(6);if(button(X,y,w-PX(28),PX(32),"Remove",B_BAD))G.confirm=G.selid+1;}
  }else if(G.sel==SEL_GUEST){
    Guest*g=&W->g[G.selid];if(!g->used){G.sel=0;return;}panel(x,y,w,PX(372));guest_name(g,b,sizeof b);text(font_get(1,24),X,y+PX(8),b,C_TXT);if(button(x+w-PX(36),y+PX(10),PX(26),PX(26),"X",B_NORM)){G.sel=0;return;}y+=PX(44);
    const char*rn=g->tride>=0&&g->tride<MAXRIDE&&W->ride[g->tride].used?W->ride[g->tride].name:"that ride";char q[120];snprintf(q,sizeof q,THOUGHT[g->thought],rn);snprintf(b,sizeof b,"\"%s\"",q);y=text_wrap(f,X,y,w-PX(28),b,THGOOD[g->thought]<0?C_COR:THGOOD[g->thought]>0?C_GRN:C_TXT)+PX(8);
    struct{const char*n;float v;u32 c;}s[6]={{"Happy",g->happy,C_GRN},{"Energy",g->energy,C_YEL},{"Hunger",g->hunger,C_COR},{"Thirst",g->thirst,C_COR},{"Restroom",g->bladder,C_COR},{"Queasy",g->queasy,0x9CC95A}};
    for(int i=0;i<6;i++){text(f,X,y,s[i].n,C_TXT);bar(X+PX(84),y+PX(4),w-PX(112),PX(10),s[i].v,s[i].c);y+=PX(21);}y+=PX(6);
    KV("Money left","%s",money(g->cash));KV("Spent here","%s",money(g->spent));KV("Rides taken","%d",g->rides);KV("Likes force around","%.1f",g->pref);
    const char*d=g->state==G_RIDE?"On a ride":g->state==G_QUEUE?"Queuing":g->state==G_SIT?"Resting":g->dest==GATE_F?"Going home":g->dest>=0?W->ride[g->dest].name:"Wandering";KV(g->dest>=0&&g->dest<GATE_F&&g->state==G_WALK?"Heading to":"Doing","%s",d);
    if(button(X,y+PX(6),w-PX(28),PX(30),G.follow?"Stop following":"Follow",G.follow?B_ON:B_NORM))G.follow=!G.follow;
  }else{
    Staff*s=&W->st[G.selid];if(!s->used){G.sel=0;return;}panel(x,y,w,PX(210));text(font_get(1,24),X,y+PX(8),STAFFN[s->type],C_TXT);if(button(x+w-PX(36),y+PX(10),PX(26),PX(26),"X",B_NORM)){G.sel=0;return;}y+=PX(48);
    KV("Wage a month","%s",money(WAGE[s->type]/4));if(s->type!=ST_FUN)KV(s->type==ST_CLEAN?"Spots cleaned":"Repairs made","%d",s->done);KV("Doing","%s",s->job>=0?W->ride[s->job].name:s->state==1?"Sweeping":s->state==3?"Performing":"On patrol");
    y+=PX(8);if(button(X,y,(w-PX(34))/2,PX(30),G.follow?"Stop following":"Follow",G.follow?B_ON:B_NORM))G.follow=!G.follow;if(button(X+(w-PX(34))/2+PX(6),y,(w-PX(34))/2,PX(30),"Let go",B_BAD)){if(s->job>=0&&W->ride[s->job].used)W->ride[s->job].mech=-1;s->used=0;G.sel=0;}
  }
}
static void builder(void){
  if(G.tool!=T_TRACK)return;
  Ride*r=&W->ride[G.tride];if(!r->used){set_tool(0,0);return;}Coaster*c=&W->co[r->coaster-1];int style=c->style;
  int w=PX(330),x=fbw-w-PX(12),y=PX(66),X=x+PX(14),R=x+w-PX(14);const Font*f=font_get(0,14);char b[200];panel(x,y,w,PX(c->closed?c->deadblocks?384:300:608));text(font_get(1,24),X,y+PX(8),r->name,C_TXT);y+=PX(44);
  int iw=w-PX(28);
  if(c->closed){
    y=text_wrap(f,X,y,iw,c->ok?"Circuit complete and tested. Connect the queue and exit to your paths, then open it.":c->failed==2?"The circuit is complete, but the train comes in too fast to stop. Remove some track and add brakes before the station.":"The circuit is complete, but the train stalls at the red marker. Remove some track and give it more height or fewer climbs.",c->ok?C_GRN:C_COR)+PX(8);
    if(c->ok){KV("Thrill","%.1f",r->thrill);KV("Force","%.1f",r->force);KV("Queasy","%.1f",r->queasy);if(c->deadblocks){snprintf(b,sizeof b,"%d block brake%s can't be used: too close to the lift top, station or another block, or the train arrives too fast or could not restart.",c->deadblocks,c->deadblocks>1?"s":"");y=text_wrap(f,X,y+PX(4),iw,b,C_YEL);}}
    y+=PX(8);if(button(X,y,iw,PX(38),"Done",B_GO)){int id=G.tride;set_tool(0,0);G.sel=SEL_RIDE;G.selid=id;return;}y+=PX(46);if(button(X,y,iw,PX(32),"Remove last piece",B_NORM))track_undo();
    if(hit_key(KEY_BACK)||hit_key(KEY_DEL))track_undo();
    return;}
  // turn
  text(f,X,y,"Direction",C_DIM);y+=PX(20);int bw=(iw-PX(8))/3;static const char*TN[3]={"Left","Straight","Right"};for(int i=0;i<3;i++)if(button(X+i*(bw+PX(4)),y,bw,PX(32),TN[i],G.tside==i-1?B_ON:B_NORM)){G.tside=i-1;if(!G.tside)G.tspec=0;}y+=PX(38);
  static const char*RN[4]={"Tight","Medium","Wide","Grand"};int rw=(iw-PX(12))/4;for(int i=0;i<4;i++)if(button(X+i*(rw+PX(4)),y,rw,PX(28),RN[i],!G.tside||G.tspec?B_OFF:G.trad==i?B_ON:B_NORM))G.trad=i;
  y+=PX(38);
  text(f,X,y,"Slope",C_DIM);y+=PX(20);static const char*SL[5]={"Dive","Down","Level","Up","Climb"};int sw=(iw-PX(16))/5;for(int i=0;i<5;i++){int s=i-2;bool no=style==2&&abs(s)>1;if(button(X+i*(sw+PX(4)),y,sw,PX(32),SL[i],no?B_OFF:G.tslope==s?B_ON:B_NORM)){G.tslope=s;G.tspec=0;}}y+=PX(42);
  text(f,X,y,"Special",C_DIM);y+=PX(20);static const struct{const char*n;int t;}SP[5]={{"Loop",P_LOOP},{"Corkscrew",P_CORK},{"Launch",P_BOOST},{"Brakes",P_BRAKE},{"Block brake",P_BLOCK}};
  for(int i=0;i<5;i++){int X2=X+(i%3)*(bw+PX(4)),Y=y+(i/3)*PX(34);bool no=style&&i<3;if(button(X2,Y,bw,PX(30),SP[i].n,no?B_OFF:G.tspec==SP[i].t?B_ON:B_NORM))G.tspec=G.tspec==SP[i].t?0:SP[i].t;}
  if(button(X+2*(bw+PX(4)),y+PX(34),bw,PX(30),G.tbank?"Banked":"Unbanked",G.tbank?B_ON:B_NORM))G.tbank=!G.tbank;
  y+=PX(76);
  bool v;const char*why;Piece p=next_piece(&v,&why);
  if(!v)text_wrap(f,X,y,iw,why,C_COR);else{snprintf(b,sizeof b,"Next piece %s",money(piece_cost(&p,style)));text(f,X,y,b,C_TXT);}y+=PX(24);
  if(button(X,y,iw,PX(42),"Build",v?B_GO:B_OFF)||hit_key(KEY_ENTER))track_build_now();
  y+=PX(50);if(button(X,y,(iw-PX(6))/2,PX(32),"Remove last",c->np>RT[r->type].w?B_NORM:B_OFF)||hit_key(KEY_BACK)||hit_key(KEY_DEL))track_undo();
  if(button(X+(iw+PX(6))/2,y,(iw-PX(6))/2,PX(32),"Finish for me",B_NORM))track_finish();
  y+=PX(44);
  s16 hx,hz,hy;u8 dr;s8 s;coaster_cursor(c,&hx,&hz,&hy,&dr,&s);KV("Height here","%d m",(int)(hy-r->h*2-1));
  if(!G.estok)text(f,X,y,"Train stalls at the red marker",C_COR);else KV("Speed here","%d km/h",(int)(MAXI(0,G.est.vend)*MPT*3.6f));
  if(hit_key(KEY_LEFT)){G.tside=MAXI(-1,G.tside-1);}if(hit_key(KEY_RIGHT)){G.tside=MINI(1,G.tside+1);}if(hit_key(KEY_UP)){G.tslope=MINI(style==2?1:2,G.tslope+1);G.tspec=0;}if(hit_key(KEY_DOWN)){G.tslope=MAXI(style==2?-1:-2,G.tslope-1);G.tspec=0;}
  y+=PX(26);if(!G.estok)y+=0;if(button(X,y,iw,PX(28),"Leave unfinished",B_NORM)){int id=G.tride;set_tool(0,0);G.sel=SEL_RIDE;G.selid=id;}
  (void)R;
}
static void newsfeed(void){
  const Font*f=font_get(0,14);int x=PX(12),y=fbh-PX(16);bool wide=fbw>PX(1420);
  for(int i=0;i<MINI(W->nnews,3);i++)if(text_w(f,W->news[i].s)+PX(34)>(fbw-PX(792))/2-PX(20))wide=false;   // would run under the toolbar
  if(!wide&&G.tab)return;
  if(!wide)y-=PX(92);int shown=0;
  for(int i=0;i<MINI(W->nnews,3)&&shown<3;i++){News*n=&W->news[i];if(W->day-n->day>14)break;int w=text_w(f,n->s)+PX(34);y-=PX(30);round_rect(x,y,w,PX(26),PX(13),C_BG,235);round_rect(x+PX(8),y+PX(8),PX(10),PX(10),PX(5),n->good>0?C_GRN:n->good<0?C_COR:0x6FA8C9,256);text(f,x+PX(24),y+PX(4),n->s,C_TXT);cover(x,y,w,PX(26));if(over(x,y,w,PX(26))){if(n->x>=0&&click(x,y,w,PX(26))){camt.c.x=n->x;camt.c.z=n->z;G.follow=false;}}shown++;}
}
static void perf_panel(void){
  if(!G.perf)return;const Font*f=font_get(0,13);int w=PX(270),x=fbw/2-w/2,y=PX(66);panel(x,y,w,PX(190));char b[96];int n=MINI(G.fi,240);float s[240],t=0;for(int i=0;i<n;i++){s[i]=G.fms[i];t+=s[i];}
  for(int i=1;i<n;i++){float v=s[i];int j=i-1;while(j>=0&&s[j]>v){s[j+1]=s[j];j--;}s[j+1]=v;}
  int X=x+PX(12);y+=PX(8);int tri=0;for(int i=0;i<g_workers;i++)tri+=V.dy[i].n;int stri=0;for(int i=0;i<g_workers;i++)stri+=V.st[i].n;
  #define L(...) do{snprintf(b,sizeof b,__VA_ARGS__);text(f,X,y,b,C_TXT);y+=PX(18);}while(0)
  L("%.0f fps, slowest 1%%: %.1f ms",n&&t>0?1000*n/t:0,n?s[MINI(n-1,n*99/100)]:0);L("Simulation   %.2f ms",G.ms[0]);L("World redraw %.2f ms",G.ms[1]);L("Moving parts %.2f ms",G.ms[2]);L("Compose      %.2f ms",G.ms[3]);L("Interface    %.2f ms",G.ms[4]);L("%d fixed + %d moving triangles",stri,tri);L("%dx%d, %d threads",fbw,fbh,g_workers);L("%d guests",W->guests);
}
static void confirm_box(void){
  if(!G.confirm)return;Ride*r=&W->ride[G.confirm-1];if(!r->used){G.confirm=0;return;}int w=PX(380),h=PX(150),x=(fbw-w)/2,y=(fbh-h)/2;fill(0,0,fbw,fbh,0x120C1C,90);cover(0,0,fbw,fbh);panel(x,y,w,h);char b[96];snprintf(b,sizeof b,"Remove %s?",r->name);text(font_get(1,24),x+PX(18),y+PX(14),b,C_TXT);text(font_get(0,14),x+PX(18),y+PX(52),"You get about half of what it cost back.",C_DIM);
  if(button(x+PX(18),y+PX(96),PX(166),PX(36),"Keep it",B_NORM))G.confirm=0;if(button(x+PX(196),y+PX(96),PX(166),PX(36),"Remove",B_BAD)){ride_remove(G.confirm-1);G.confirm=0;G.sel=0;sfx(SFX_CRUNCH,.8f);}
}
static void start_world(int sc){world_new(sc);game_load_done();G.speed=1;static const char*T1="Start with a path from the gate, then a ride. Guests are on their way";toast(1,"%s",T1);G.toastt=7;}
static void load_slot(const char*n){if(world_load(n)){game_load_done();G.own=!strcmp(n,slot("auto",W->scenario));toast(1,"Welcome back");}else toast(0,"That save could not be read");}
static void title_screen(void){
  cover(0,0,fbw,fbh);fill(0,0,fbw,fbh,0x2A2238,70);const Font*f=font_get(0,14),*b=font_get(0,16);int w=PX(860),x=(fbw-w)/2,y=MAXI(PX(20),fbh/2-PX(345));const Font*T=font_get(1,72);bool p=In.press[0];if(G.askstart)In.press[0]=false;
  const char*nm="Loop & Ledger";int tw=text_w(T,nm);text(T,(fbw-tw)/2+PX(3),y+PX(4),nm,0x1A1226);text(T,(fbw-tw)/2,y,nm,C_YEL);y+=T->line+PX(2);const char*sb="Build the park. Bend the track. Balance the books.";text(b,(fbw-text_w(b,sb))/2,y,sb,C_TXT);y+=PX(44);
  static const u32 BC[4]={0x7DB04B,0x35B0BE,0xD69A5C,0xF6C945};static const int TH[4]={TN_SCEN+SC_OAK,TN_SCEN+SC_PALM,TN_SCEN+SC_CACTUS,R_HALO};int cw=(w-PX(36))/4,ch=PX(372);
  static bool au[4],sv[4],ex[4];static int exn;static const char*SN[4]={"quick","replaced","autosave","park1"},*LN_[4]={"Load quick save","Replaced autosave","Preview autosave","Preview saved park"};if(exn++%30==0){for(int i=0;i<4;i++){au[i]=save_exists(slot("auto",i));sv[i]=save_exists(slot("saved",i));}for(int i=0;i<4;i++)ex[i]=save_exists(SN[i]);}
  for(int i=0;i<4;i++){int X=x+i*(cw+PX(12));bool hv=!G.askstart&&over(X,y,cw,ch);panel(X,y-(hv?PX(4):0),cw,ch);int Y=y-(hv?PX(4):0);round_rect(X+PX(8),Y+PX(8),cw-PX(16),PX(110),PX(8),BC[i],256);draw_thumb(TH[i],X+PX(20),Y+PX(12),cw-PX(40),PX(102),256);
    text(font_get(1,22),X+PX(12),Y+PX(124),SCN[i].name,C_TXT);int q=text_wrap(f,X+PX(12),Y+PX(152),cw-PX(22),SCN[i].blurb,C_DIM);char g[80];if(SCN[i].months){snprintf(g,sizeof g,"%d guests in %d months",SCN[i].guests,SCN[i].months);text(f,X+PX(12),MAXI(q+PX(4),Y+PX(262)),g,C_YEL);}
    int bx=X+PX(10),bw=cw-PX(20),b1=Y+ch-PX(82),b2=Y+ch-PX(42),hw=(bw-PX(6))/2;bool go=false;
    if(au[i]){if(button(bx,b1,bw,PX(34),"Continue",B_GO)){load_slot(slot("auto",i));exn=0;return;}go=button(bx,b2,sv[i]?hw:bw,PX(32),"Start over",B_NORM);}
    else go=button(bx,sv[i]?b1:b2,bw,PX(34),"Start",B_GO);
    if(sv[i]&&button(au[i]?bx+hw+PX(6):bx,b2,au[i]?hw:bw,PX(32),au[i]?"Load saved":"Load saved park",B_NORM)){load_slot(slot("saved",i));exn=0;return;}
    if(go){if(au[i])G.askstart=i+1;else{start_world(i);exn=0;return;}}}
  y+=ch+PX(18);int bw=(w-PX(36))/4,k=0;
  for(int i=0;i<4;i++)if(i==0||ex[i]){if(button(x+k%3*(bw+PX(12)),y+k/3*PX(46),bw,PX(38),LN_[i],ex[i]?B_NORM:B_OFF)){load_slot(SN[i]);exn=0;return;}k++;}   // the last two are file names the first preview used
  if(button(x+3*(bw+PX(12)),y,bw,PX(38),"Quit",B_NORM))plat_quit();
  if(G.askstart){In.press[0]=p;int s=G.askstart-1,W2=PX(420),h=PX(162),X=(fbw-W2)/2,Y=(fbh-h)/2;fill(0,0,fbw,fbh,0x120C1C,110);panel(X,Y,W2,h);char q[96];snprintf(q,sizeof q,"Start %s over?",SCN[s].name);text(font_get(1,24),X+PX(18),Y+PX(14),q,C_TXT);text_wrap(f,X+PX(18),Y+PX(50),W2-PX(36),sv[s]?"The new park will replace its autosave. The park you saved yourself stays.":"The new park will replace its autosave.",C_DIM);
    if(button(X+PX(18),Y+PX(108),PX(186),PX(36),"Keep my park",B_GO)||hit_key(KEY_ESC))G.askstart=0;else if(button(X+PX(216),Y+PX(108),PX(186),PX(36),"Start over",B_BAD)){start_world(s);exn=0;}}
}
static void menu_screen(void){
  cover(0,0,fbw,fbh);fill(0,0,fbw,fbh,0x120C1C,110);int w=PX(420),h=PX(560),x=(fbw-w)/2,y=(fbh-h)/2;panel(x,y,w,h);text(font_get(1,28),x+PX(20),y+PX(14),"Paused",C_TXT);y+=PX(62);int X=x+PX(20),iw=w-PX(40);
  if(button(X,y,iw,PX(38),"Back to the park",B_GO)||hit_key(KEY_ESC)){G.menu=false;return;}y+=PX(46);
  if(button(X,y,iw,PX(36),"Save park",B_NORM)){if(world_save(slot("saved",W->scenario))){toast(1,"Park saved");G.menu=false;}else toast(0,"Could not write the save file");}y+=PX(42);
  if(button(X,y,iw,PX(36),"Load saved park",save_exists(slot("saved",W->scenario))?B_NORM:B_OFF)){autosave();if(world_load(slot("saved",W->scenario))){game_load_done();toast(1,"Loaded");}else toast(0,"That save could not be read");}y+=PX(42);
  if(button(X,y,(iw-PX(6))/2,PX(36),"Full screen (F11)",B_NORM))plat_toggle_fullscreen();if(button(X+(iw+PX(6))/2,y,(iw-PX(6))/2,PX(36),g_mute?"Sound: off":"Sound: on",B_NORM))g_mute=!g_mute;y+=PX(42);
  if(button(X,y,(iw-PX(6))/2,PX(36),G.savebad?"Leave unsaved":"Title screen",G.savebad?B_BAD:B_NORM)){if(!autosave()&&!G.savebad){G.savebad=true;toast(0,"The park could not be saved. Is the disk full?");return;}G.savebad=false;G.title=true;G.menu=false;set_tool(0,0);}if(button(X+(iw+PX(6))/2,y,(iw-PX(6))/2,PX(36),"Quit",B_BAD))plat_quit();y+=PX(52);
  const Font*f=font_get(0,14);static const char*K[8][2]={{"Move","WASD, or drag with right mouse"},{"Zoom","Mouse wheel"},{"Turn the view","Q and E, or drag middle mouse"},{"Turn a building","R"},{"Speed","Space pauses, 1 to 4"},{"Coaster builder","Arrows, Enter to build, Backspace"},{"Quick save, load","F5, F9"},{"Speed readout","F3"}};
  for(int i=0;i<8;i++){text(f,X,y,K[i][0],C_DIM);text(f,X+PX(140),y,K[i][1],C_TXT);y+=PX(21);}
}
static void ui_frame(float dt){
  if(G.title)title_screen();
  else{
    bool block=G.confirm||G.menu;bool p=In.press[0];int nk=In.nk;if(block){In.press[0]=false;In.nk=0;}
    topbar();if(G.tab)catalogue();inspector();builder();newsfeed();toolbar();perf_panel();
    if(G.tool&&G.tool!=T_TRACK&&G.hover&&!G.wasover){const Font*f=font_get(0,14);char b[120]="";if(G.tool==T_RIDE||G.tool==T_PATH||G.tool==T_QUEUE){if(G.why)snprintf(b,sizeof b,"%s",G.why);else if(G.pcost)snprintf(b,sizeof b,"%s%s%s",money(G.pcost),G.warn?".  ":"",G.warn?G.warn:"");}if(b[0]){int w=text_w(f,b)+PX(16),x=(int)In.mx+PX(18),y=(int)In.my+PX(16);if(x+w>fbw)x=fbw-w;round_rect(x,y,w,PX(26),PX(6),C_BG,240);text(f,x+PX(8),y+PX(4),b,G.why?C_COR:C_YEL);}}
    if(block){In.press[0]=p;In.nk=nk;}if(G.confirm)confirm_box();else if(G.menu)menu_screen();
  }
  if(G.toastt>0){G.toastt-=dt;const Font*f=font_get(0,16);int w=text_w(f,G.toast)+PX(36),h=PX(38),x=(fbw-w)/2,y=G.title?PX(20):fbh-PX(148);int a=(int)(clampf(G.toastt*3,0,1)*250);round_rect(x,y,w,h,PX(19),G.toastgood?C_YEL:C_COR,a);if(a>120)text(f,x+PX(18),y+(h-f->line)/2,G.toast,C_INK);}
}
