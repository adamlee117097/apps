export function rng(s){return()=>{s|=0;s=s+0x6D2B79F5|0;let t=Math.imul(s^s>>>15,1|s);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296}}
export const med=a=>{const b=[...a].sort((x,y)=>x-y);return b[b.length>>1]};
export const pct=(a,p)=>{const b=[...a].sort((x,y)=>x-y);return b[Math.min(b.length-1,Math.floor(b.length*p))]};
// Grid has a 1-tile blocked border: S = N+2, so no bounds tests. walk: 1 = path tile.
export function makePark(N,kind,seed=1){
  const S=N+2,walk=new Uint8Array(S*S),r=rng(seed);
  const set=(x,y,v)=>{if(x>0&&y>0&&x<=N&&y<=N)walk[y*S+x]=v};
  if(kind==='open'){for(let y=1;y<=N;y++)for(let x=1;x<=N;x++)walk[y*S+x]=1;}
  else { // footpath network: corridors on an irregular lattice, some links removed, a few plazas
    const xs=[],ys=[];for(let p=2;p<N;p+=4+(r()*4|0))xs.push(p);for(let p=2;p<N;p+=4+(r()*4|0))ys.push(p);
    for(const y of ys)for(let i=0;i+1<xs.length;i++)if(r()<.85)for(let x=xs[i];x<=xs[i+1];x++)set(x,y,1);
    for(const x of xs)for(let i=0;i+1<ys.length;i++)if(r()<.85)for(let y=ys[i];y<=ys[i+1];y++)set(x,y,1);
    for(let k=0;k<N/12;k++){const cx=xs[r()*xs.length|0],cy=ys[r()*ys.length|0];for(let y=-2;y<=2;y++)for(let x=-2;x<=2;x++)set(cx+x,cy+y,1);}
    // keep largest component
    const lab=new Int32Array(S*S);let best=0,bl=0,c=0;
    for(let s=0;s<S*S;s++)if(walk[s]&&!lab[s]){c++;const q=[s];lab[s]=c;for(let h=0;h<q.length;h++)for(const d of[1,-1,S,-S]){const n=q[h]+d;if(walk[n]&&!lab[n]){lab[n]=c;q.push(n)}}if(q.length>best){best=q.length;bl=c}}
    for(let s=0;s<S*S;s++)if(lab[s]!==bl)walk[s]=0;
  }
  const cells=[];for(let i=0;i<S*S;i++)if(walk[i])cells.push(i);
  return{N,S,walk,cells:Int32Array.from(cells)};
}
export const INF=0xffff;
export function bfs(walk,S,goal,dist,q){
  dist.fill(INF);let h=0,t=0;dist[goal]=0;q[t++]=goal;
  while(h<t){const c=q[h++],d=dist[c]+1;let n=c+1;
    if(walk[n]!==0&&dist[n]===INF){dist[n]=d;q[t++]=n} n=c-1;
    if(walk[n]!==0&&dist[n]===INF){dist[n]=d;q[t++]=n} n=c+S;
    if(walk[n]!==0&&dist[n]===INF){dist[n]=d;q[t++]=n} n=c-S;
    if(walk[n]!==0&&dist[n]===INF){dist[n]=d;q[t++]=n}}
  return t;
}
export function dirs(walk,S,dist,dir){ // 0..3 = +x,-x,+y,-y ; 255 none
  for(let c=S+1,e=S*S-S-1;c<e;c++){ if(walk[c]===0||dist[c]===INF||dist[c]===0){dir[c]=255;continue}
    const d=dist[c]-1; dir[c]=dist[c+1]===d?0:dist[c-1]===d?1:dist[c+S]===d?2:3;}
}
// Binary heap over typed arrays, lazy deletion. Used by Dijkstra (h=0) and A* (Manhattan).
export class Heap{constructor(n){this.k=new Int32Array(n);this.v=new Int32Array(n);this.n=0}
 push(k,v){let i=this.n++;const K=this.k,V=this.v;while(i>0){const p=(i-1)>>1;if(K[p]<=k)break;K[i]=K[p];V[i]=V[p];i=p}K[i]=k;V[i]=v}
 pop(){const K=this.k,V=this.v,r=V[0];this.topk=K[0];const n=--this.n;if(n>0){const k=K[n],v=V[n];let i=0;for(;;){let c=2*i+1;if(c>=n)break;if(c+1<n&&K[c+1]<K[c])c++;if(K[c]>=k)break;K[i]=K[c];V[i]=V[c];i=c}K[i]=k;V[i]=v}return r}}
export function dijkstra(cost,S,goal,dist,heap){ // cost 0 = blocked, else entry cost
  dist.fill(0x7fffffff);heap.n=0;dist[goal]=0;heap.push(0,goal);let pops=0;
  while(heap.n>0){const c=heap.pop(),k=heap.topk;if(k>dist[c])continue;pops++;const nd=k+cost[c];
    for(let i=0;i<4;i++){const n=i===0?c+1:i===1?c-1:i===2?c+S:c-S;if(cost[n]!==0&&nd<dist[n]){dist[n]=nd;heap.push(nd,n)}}}
  return pops;
}
export class AStar{constructor(S){this.S=S;const n=S*S;this.g=new Int32Array(n);this.stamp=new Uint32Array(n);this.closed=new Uint32Array(n);this.par=new Int32Array(n);this.heap=new Heap(n*4);this.id=0;this.exp=0}
 find(walk,s,t,out){const S=this.S,{g,stamp,closed,par,heap}=this,id=++this.id;heap.n=0;const tx=t%S,ty=t/S|0;
  g[s]=0;stamp[s]=id;par[s]=-1;heap.push(0,s);let exp=0;
  while(heap.n>0){const c=heap.pop();if(closed[c]===id)continue;closed[c]=id;exp++;if(c===t){let l=0;for(let p=c;p!==-1;p=par[p])out[l++]=p;this.exp+=exp;return l}
   const ng=g[c]+1;for(let i=0;i<4;i++){const n=i===0?c+1:i===1?c-1:i===2?c+S:c-S;if(walk[n]===0||closed[n]===id)continue;
    if(stamp[n]!==id||ng<g[n]){stamp[n]=id;g[n]=ng;par[n]=c;const x=n%S,y=n/S|0;const h=(x>tx?x-tx:tx-x)+(y>ty?y-ty:ty-y);heap.push(((ng+h)<<10)+Math.min(h,1023),n)}}}
  this.exp+=exp;return 0}}
// Incremental unit-weight repair. Insert: relax outward. Delete: find cells whose every shortest support is lost, then refill from the rim.
export class Repair{constructor(n){this.q=new Int32Array(n*4);this.a=new Int32Array(n);this.mark=new Uint8Array(n);this.b=Array.from({length:0});this.heap=new Heap(n*8)}
 insert(walk,S,dist,c){ // walk[c] already 1
  const q=this.q;let h=0,t=0,b=INF;for(const d of[1,-1,S,-S]){const n=c+d;if(walk[n]&&dist[n]<b)b=dist[n]}
  if(b===INF){dist[c]=INF;return 0}dist[c]=b+1;q[t++]=c;
  while(h<t){const u=q[h++],nd=dist[u]+1;for(let i=0;i<4;i++){const n=i===0?u+1:i===1?u-1:i===2?u+S:u-S;if(walk[n]!==0&&dist[n]>nd){dist[n]=nd;q[t++]=n}}}
  return t}
 remove(walk,S,dist,c){ // walk[c] already 0
  const q=this.q,a=this.a,mark=this.mark,heap=this.heap;let h=0,t=0,na=0;const old=dist[c];dist[c]=INF;
  for(const d of[1,-1,S,-S]){const n=c+d;if(walk[n]&&dist[n]===old+1)q[t++]=n}
  while(h<t){const u=q[h++];if(mark[u])continue;const du=dist[u];let sup=false;
   for(let i=0;i<4;i++){const n=i===0?u+1:i===1?u-1:i===2?u+S:u-S;if(walk[n]!==0&&mark[n]===0&&dist[n]===du-1){sup=true;break}}
   if(sup)continue;mark[u]=1;a[na++]=u;
   for(let i=0;i<4;i++){const n=i===0?u+1:i===1?u-1:i===2?u+S:u-S;if(walk[n]!==0&&mark[n]===0&&dist[n]===du+1)q[t++]=n}}
  heap.n=0;for(let i=0;i<na;i++){const u=a[i];let b=INF;for(let k=0;k<4;k++){const n=k===0?u+1:k===1?u-1:k===2?u+S:u-S;if(walk[n]!==0&&mark[n]===0&&dist[n]<b)b=dist[n]}dist[u]=b===INF?INF:b+1;if(b!==INF)heap.push(b+1,u)}
  for(let i=0;i<na;i++)mark[a[i]]=0;
  while(heap.n>0){const u=heap.pop(),k=heap.topk;if(k>dist[u])continue;const nd=k+1;for(let i=0;i<4;i++){const n=i===0?u+1:i===1?u-1:i===2?u+S:u-S;if(walk[n]!==0&&dist[n]>nd){dist[n]=nd;heap.push(nd,n)}}}
  return na}}
