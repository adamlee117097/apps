// Dial bucket queue, junction graph compression, all-guests replan after an edit, queue storage.
import {makePark,rng,med,bfs,dijkstra,Heap,AStar,INF} from './lib.mjs';
const T=(f,inner,rep=15)=>{for(let i=0;i<3;i++)f();const a=[];for(let i=0;i<rep;i++){const t=performance.now();f();a.push((performance.now()-t)*1000/inner)}return `${med(a).toFixed(1)} us (min ${Math.min(...a).toFixed(1)}, max ${Math.max(...a).toFixed(1)})`};
function dial(cost,S,goal,dist,maxC,B){ // circular buckets as growable typed stacks
  dist.fill(0x7fffffff);const M=maxC+1,len=new Int32Array(M);dist[goal]=0;B[0][len[0]++]=goal;let left=1;
  for(let d=0;left>0;d++){const b=d%M,s=B[b];while(len[b]>0){const c=s[--len[b]];left--;if(dist[c]!==d)continue;const nd=d+cost[c];
    for(let i=0;i<4;i++){const n=i===0?c+1:i===1?c-1:i===2?c+S:c-S;if(cost[n]!==0&&nd<dist[n]){dist[n]=nd;const z=nd%M;B[z][len[z]++]=n;left++}}}}}
for(const N of[64,128]){const {S,walk,cells}=makePark(N,'paths',7),n=S*S,r=rng(3),D=50;
 const goals=Array.from({length:D},()=>cells[r()*cells.length|0]),cost=new Uint8Array(n);for(const c of cells)cost[c]=r()<.15?3:r()<.3?2:1;
 const a=new Int32Array(n),b=new Int32Array(n),hp=new Heap(n*4),B=Array.from({length:4},()=>new Int32Array(n*2));
 let bad=0;for(const g of goals){dijkstra(cost,S,g,a,hp);dial(cost,S,g,b,3,B);for(let i=0;i<n;i++)if(a[i]!==b[i]){bad++;break}}
 let junc=0;for(const c of cells){const E=walk[c+1],W=walk[c-1],U=walk[c+S],V=walk[c-S],k=E+W+U+V;if(k!==2)junc++;else if(!(E&&W)&&!(U&&V))junc++}
 console.log(`${N} paths: tiles ${cells.length}, decision nodes (junction, corner or dead end) ${junc}; Dial bucket map ${T(()=>{for(const g of goals)dial(cost,S,g,b,3,B)},D)}; mismatches vs heap ${bad}`);
 const A=new AStar(S),out=new Int32Array(n);
 for(const G of[1000,5000]){const st=Int32Array.from({length:G},()=>cells[r()*cells.length|0]),gi=Int32Array.from({length:G},()=>r()*D|0);
  console.log(`  replan ${G} guests after edit, A*: ${T(()=>{for(let i=0;i<G;i++)A.find(walk,st[i],goals[gi[i]],out)},1)}`)}
 const d16=new Uint16Array(n),q=new Int32Array(n);console.log(`  rebuild all 50 maps BFS: ${T(()=>{for(const g of goals)bfs(walk,S,g,d16,q)},1)}`)}
