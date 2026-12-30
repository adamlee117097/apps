// usage: node ticks.mjs N guests mode ; prints JSON {med,p95,p99,max} in us per tick
import {makePark,rng,med,pct,bfs,dirs,AStar,INF} from './lib.mjs';
const [N,G,mode]=[+process.argv[2],+process.argv[3],process.argv[4]];
const P=makePark(N,'paths',7),{S,walk,cells}=P,n=S*S,r=rng(11),D=50,NEEDS=6;
const goals=Array.from({length:D},()=>cells[r()*cells.length|0]);
const dist=goals.map(g=>{const d=new Uint16Array(n);bfs(walk,S,g,d,new Int32Array(n));return d});
const dir=dist.map(d=>{const o=new Uint8Array(n);dirs(walk,S,d,o);return o});
const DD=new Uint16Array(D*n),DI=new Uint8Array(D*n);for(let k=0;k<D;k++){DD.set(dist[k],k*n);DI.set(dir[k],k*n)}
// per-cell-first layout: all 50 distances for one cell are adjacent
const CD=new Uint16Array(D*n);for(let c=0;c<n;c++)for(let k=0;k<D;k++)CD[c*D+k]=dist[k][c];
const type=new Uint8Array(D),price=new Float32Array(D),qual=new Float32Array(D),wait=new Float32Array(D);
for(let k=0;k<D;k++){type[k]=r()*NEEDS|0;price[k]=r()*10;qual[k]=r();wait[k]=r()*20}
const step=Int32Array.of(1,-1,S,-S);
let seed=12345|0;const rnd=()=>{seed^=seed<<13;seed^=seed>>>17;seed^=seed<<5;return(seed>>>0)/4294967296};
// SoA guests
const cell=new Int32Array(G),next=new Int32Array(G),prog=new Float32Array(G),speed=new Float32Array(G),goal=new Uint8Array(G),money=new Float32Array(G),needs=new Float32Array(G*NEEDS),occ=new Uint16Array(n),px=new Float32Array(G),py=new Float32Array(G);
const head=new Int32Array(n).fill(-1),link=new Int32Array(G);
for(let i=0;i<G;i++){cell[i]=next[i]=cells[r()*cells.length|0];prog[i]=r();speed[i]=.03+.03*r();goal[i]=r()*D|0;money[i]=20+r()*80;occ[cell[i]]++;for(let k=0;k<NEEDS;k++)needs[i*NEEDS+k]=r()}
const objs=mode.startsWith('obj')?Array.from({length:G},(_,i)=>({id:i,cell:cell[i],next:next[i],prog:prog[i],speed:speed[i],goal:goal[i],money:money[i],needs:Array.from(needs.subarray(i*NEEDS,i*NEEDS+NEEDS)),x:0,y:0})):null;
let decisions=0;
function decide(i){decisions++;const b=cell[i]*D,nb=i*NEEDS,m=money[i];let best=-1e9,bk=0;
  for(let k=0;k<D;k++){if(price[k]>m)continue;const s=needs[nb+type[k]]*10+qual[k]*3-CD[b+k]*.05-wait[k]*.1+rnd();if(s>best){best=s;bk=k}}goal[i]=bk}
function decideObj(o){decisions++;const b=o.cell*D,m=o.money;let best=-1e9,bk=0;
  for(let k=0;k<D;k++){if(price[k]>m)continue;const s=o.needs[type[k]]*10+qual[k]*3-CD[b+k]*.05-wait[k]*.1+rnd();if(s>best){best=s;bk=k}}o.goal=bk}
function needsStep(i,dt){const nb=i*NEEDS;for(let k=0;k<NEEDS;k++){const v=needs[nb+k]+.0005*dt*(k+1);needs[nb+k]=v>1?0:v}}
function arrive(i){const c=next[i];occ[cell[i]]--;occ[c]++;cell[i]=c;const d=DI[goal[i]*n+c];
  if(d===255){needs[i*NEEDS+type[goal[i]]]=0;goal[i]=rnd()*D|0;next[i]=c}else next[i]=c+step[d]}
function move(){for(let i=0;i<G;i++){let p=prog[i]+speed[i];if(p>=1){p-=1;arrive(i)}prog[i]=p;const c=cell[i],e=next[i],x=c%S,y=(c/S)|0;px[i]=x+(e%S-x)*p;py[i]=y+(((e/S)|0)-y)*p}}
function moveNoPos(){for(let i=0;i<G;i++){let p=prog[i]+speed[i];if(p>=1){p-=1;arrive(i)}prog[i]=p}}
function separate(){ // rebuild tile lists, push apart within own tile, at most 8 tests per guest
  head.fill(-1);for(let i=0;i<G;i++){const c=cell[i];link[i]=head[c];head[c]=i}
  for(let i=0;i<G;i++){let ax=0,ay=0,t=0;for(let j=link[i];j!==-1&&t<8;j=link[j],t++){const dx=px[i]-px[j],dy=py[i]-py[j],q=dx*dx+dy*dy+1e-4;if(q<.04){const w=.002/q;ax+=dx*w;ay+=dy*w}}px[i]+=ax;py[i]+=ay}}
function moveObj(){for(let i=0;i<G;i++){const o=objs[i];o.prog+=o.speed;if(o.prog>=1){o.prog-=1;const c=o.next;occ[o.cell]--;occ[c]++;o.cell=c;const d=DI[o.goal*n+c];if(d===255){o.needs[type[o.goal]]=0;o.goal=rnd()*D|0}else o.next=c+step[d]}const x=o.cell%S,y=(o.cell/S)|0;o.x=x+(o.next%S-x)*o.prog;o.y=y+(((o.next/S)|0)-y)*o.prog}}
const A=new AStar(S),out=new Int32Array(n);
const every=k=>t=>{move();for(let i=t%k;i<G;i+=k){needsStep(i,k);decide(i)}};
const modes={
 moveonly:()=>move(),
 movenopos:()=>moveNoPos(),
 decideall:()=>{move();for(let i=0;i<G;i++){needsStep(i,1);decide(i)}},
 stag16:every(16),stag64:every(64),
 burst64:t=>{move();if(t%64===0)for(let i=0;i<G;i++){needsStep(i,64);decide(i)}},
 stag64sep:t=>{every(64)(t);separate()},
 stag64astar:t=>{move();for(let i=t%64;i<G;i+=64){needsStep(i,64);decide(i);A.find(walk,cell[i],goals[goal[i]],out)}},
 objall:()=>{moveObj();for(const o of objs){for(let k=0;k<NEEDS;k++){const v=o.needs[k]+.0005*(k+1);o.needs[k]=v>1?0:v}decideObj(o)}},
 objstag64:t=>{moveObj();for(let i=t%64;i<G;i+=64){const o=objs[i];for(let k=0;k<NEEDS;k++){const v=o.needs[k]+.032*(k+1);o.needs[k]=v>1?0:v}decideObj(o)}},
};
const f=modes[mode];for(let t=0;t<1000;t++)f(t);
const a=[];for(let t=0;t<2048;t++){const s=performance.now();f(t);a.push((performance.now()-s)*1000)}
console.log(JSON.stringify({med:med(a),mean:a.reduce((x,y)=>x+y)/a.length,p99:pct(a,.99)}));
