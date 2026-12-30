// per-tick allocation styles, 5k agents. usage: node alloc.js <variant> [N] [ticks]
const {PerformanceObserver,performance,constants}=require('perf_hooks');
const variant=process.argv[2],N=+(process.argv[3]||5000),T=+(process.argv[4]||3600);
const K={[constants.NODE_PERFORMANCE_GC_MINOR]:'minor',[constants.NODE_PERFORMANCE_GC_MAJOR]:'major',[constants.NODE_PERFORMANCE_GC_INCREMENTAL]:'incremental',[constants.NODE_PERFORMANCE_GC_WEAKCB]:'weakcb'};
const ev=[]; const obs=new PerformanceObserver(l=>{for(const e of l.getEntries()) ev.push([K[e.detail.kind],e.duration,e.startTime]);}); obs.observe({entryTypes:['gc']});
const px=new Float64Array(N).map((_,i)=>i%200),py=new Float64Array(N).map((_,i)=>(i*7)%200);
const ring=[]; let poolArr=[],px2=new Float64Array(N),py2=new Float64Array(N),kind=new Uint8Array(N),out=0;
for(let i=0;i<N;i++) poolArr.push({x:0.5,y:0.5,kind:0,near:null});
function shortLived(t){ // 1 intent object + 1 pos object + closures/map/filter per agent, dead at end of tick
  const intents=[]; for(let i=0;i<N;i++) intents.push({pos:{x:px[i]+0.01,y:py[i]+0.01},kind:(i+t)%5});
  const mv=intents.filter(a=>a.kind!==0).map(a=>({x:a.pos.x*0.999,y:a.pos.y*0.999})); let s=0; for(const m of mv)s+=m.x+m.y; return s;}
function retained(t){ // same objects but kept 120 ticks (history/event queue) -> survive scavenges
  const intents=[]; for(let i=0;i<N;i++) intents.push({pos:{x:px[i]+0.01,y:py[i]+0.01},kind:(i+t)%5});
  ring[t%120]=intents; let s=0; for(let i=0;i<N;i++){const a=intents[i]; if(a.kind!==0)s+=a.pos.x*0.999+a.pos.y*0.999;} return s;}
function pooled(t){ let s=0; for(let i=0;i<N;i++){const o=poolArr[i]; o.x=px[i]+0.01;o.y=py[i]+0.01;o.kind=(i+t)%5;} for(let i=0;i<N;i++){const o=poolArr[i]; if(o.kind!==0)s+=o.x*0.999+o.y*0.999;} return s;}
function typed(t){ let s=0; for(let i=0;i<N;i++){px2[i]=px[i]+0.01;py2[i]=py[i]+0.01;kind[i]=(i+t)%5;} for(let i=0;i<N;i++) if(kind[i]!==0)s+=px2[i]*0.999+py2[i]*0.999; return s;}
function scalar(t){ // temp vec per agent that never escapes: escape analysis should remove it
  let s=0; for(let i=0;i<N;i++){const p={x:px[i]+0.01,y:py[i]+0.01}; const k=(i+t)%5; if(k!==0)s+=p.x*0.999+p.y*0.999;} return s;}
const f={shortLived,retained,pooled,typed,scalar}[variant];
const d=new Float64Array(T); let t=0; const W=600; for(let i=0;i<W;i++) out+=f(i);
setTimeout(()=>{ ev.length=0; const c0=performance.now();
 (function chunk(){ const e=Math.min(T,t+60); for(;t<e;t++){const a=performance.now(); out+=f(t+W); d[t]=performance.now()-a;} if(t<T) setImmediate(chunk); else setTimeout(()=>{
  const wall=performance.now()-c0; const r={}; for(const [k,du] of ev){r[k]??={n:0,total_ms:0,max_ms:0}; r[k].n++; r[k].total_ms+=du; r[k].max_ms=Math.max(r[k].max_ms,du);} for(const k in r){r[k].total_ms=+r[k].total_ms.toFixed(2);r[k].max_ms=+r[k].max_ms.toFixed(2);} d.sort();
  console.log(JSON.stringify({variant,n:N,ticks:T,med_us:+(d[T>>1]*1000).toFixed(1),p99_us:+(d[(T*.99)|0]*1000).toFixed(1),max_us:+(d[T-1]*1000).toFixed(1),gc:r}));},50); })(); },50);
