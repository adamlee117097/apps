import {makePark,rng,med,pct,bfs,dirs,dijkstra,Heap,AStar,Repair,INF} from './lib.mjs';
const now=()=>performance.now();const REP=15;
const reps=(f,inner,warm=3)=>{for(let i=0;i<warm;i++)f();const a=[];for(let i=0;i<REP;i++){const t=now();f();a.push((now()-t)*1000/inner)}return{med:med(a),lo:Math.min(...a),hi:Math.max(...a)}};
const f=o=>`${o.med.toFixed(1)} us (min ${o.lo.toFixed(1)}, max ${o.hi.toFixed(1)})`;
for(const N of[64,128])for(const kind of['paths','open']){
  const P=makePark(N,kind,7),{S,walk,cells}=P,n=S*S,r=rng(3);
  const dist=new Uint16Array(n),q=new Int32Array(n),dir=new Uint8Array(n),D=50;
  const goals=Array.from({length:D},()=>cells[r()*cells.length|0]);
  console.log(`\n== ${N}x${N} ${kind}: ${cells.length} walkable of ${N*N}`);
  console.log('BFS distance map        ',f(reps(()=>{for(let k=0;k<4;k++)for(const g of goals)bfs(walk,S,g,dist,q)},200)));
  console.log('BFS + direction bytes   ',f(reps(()=>{for(let k=0;k<4;k++)for(const g of goals){bfs(walk,S,g,dist,q);dirs(walk,S,dist,dir)}},200)));
  const cost=new Uint8Array(n);for(const c of cells)cost[c]=r()<.15?3:r()<.3?2:1;const d32=new Int32Array(n),hp=new Heap(n*4);
  console.log('Dijkstra heap, costs 1-3',f(reps(()=>{for(const g of goals)dijkstra(cost,S,g,d32,hp)},50)));
  const maps=goals.map(g=>{const d=new Uint16Array(n);bfs(walk,S,g,d,q);return d});
  // A*: random start to random one of the 50 goals
  const A=new AStar(S),out=new Int32Array(n),Q=2000,ss=new Int32Array(Q),gi=new Int32Array(Q);for(let i=0;i<Q;i++){ss[i]=cells[r()*cells.length|0];gi[i]=r()*D|0}
  let len=0;const ra=reps(()=>{A.exp=0;len=0;for(let i=0;i<Q;i++)len+=A.find(walk,ss[i],goals[gi[i]],out)},Q);
  let bad=0;for(let i=0;i<Q;i++)if(A.find(walk,ss[i],goals[gi[i]],out)-1!==maps[gi[i]][ss[i]])bad++;
  A.exp=0;for(let i=0;i<Q;i++)A.find(walk,ss[i],goals[gi[i]],out);
  console.log('A* one agent            ',f(ra),`mean path ${(len/Q).toFixed(0)} tiles, mean expanded ${(A.exp/Q).toFixed(0)}, wrong lengths ${bad}`);
  // Repair of all 50 maps for one edit
  const R=new Repair(n),E=200,ta=[],tr=[],na=[],tf=[];let wrong=0;const chk=new Uint16Array(n);
  for(let e=-50;e<E;e++){const c=cells[r()*cells.length|0];
    walk[c]=0;let t=now(),af=0;for(const m of maps)af+=R.remove(walk,S,m,c);let dt=now()-t;
    if(e>=0&&e%10===0)for(let k=0;k<D;k+=7){if(goals[k]===c)continue;bfs(walk,S,goals[k],chk,q);for(let i=0;i<n;i++)if(walk[i]&&chk[i]!==maps[k][i]){wrong++;break}}
    // if goal itself removed, its map is rebuilt below
    walk[c]=1;let t2=now();for(let k=0;k<D;k++)if(goals[k]!==c)R.insert(walk,S,maps[k],c);let dt2=now()-t2;
    for(let k=0;k<D;k++)if(goals[k]===c)bfs(walk,S,c,maps[k],q);
    if(e>=0&&e%10===0)for(let k=0;k<D;k+=7){bfs(walk,S,goals[k],chk,q);for(let i=0;i<n;i++)if(walk[i]&&chk[i]!==maps[k][i]){wrong++;break}}
    const t3=now();for(let k=0;k<D;k++)bfs(walk,S,goals[k],chk,q);const dt3=now()-t3;
    if(e>=0){tr.push(dt*1000);ta.push(dt2*1000);na.push(af/D);tf.push(dt3*1000)}}
  console.log(`One edit, 50 maps: remove repair med ${med(tr).toFixed(0)} p95 ${pct(tr,.95).toFixed(0)} max ${Math.max(...tr).toFixed(0)} us (affected cells/map med ${med(na).toFixed(1)}, mean ${(na.reduce((a,b)=>a+b)/E).toFixed(1)}); add repair med ${med(ta).toFixed(0)} p95 ${pct(ta,.95).toFixed(0)} max ${Math.max(...ta).toFixed(0)} us; full 50 BFS med ${med(tf).toFixed(0)} us; mismatches ${wrong}`);
}
for(const N of[64,128]){const n=(N+2)**2;for(const[nm,T]of[['Uint16 distance',Uint16Array],['Uint8 direction',Uint8Array]]){const a=Array.from({length:50},()=>new T(n));console.log(`memory ${N}: 50 x ${nm} = ${(a.reduce((s,x)=>s+x.byteLength,0)/1024).toFixed(0)} KiB`)}}
