// usage: node agents.js <variant> <N>   -> prints {variant,n,med_us,p99_us,sum}
const [,,variant,Ns]=process.argv; const N=+Ns;
const {performance}=require('perf_hooks');
let seed=12345; const rnd=()=>{seed=(seed*1664525+1013904223)>>>0; return seed/4294967296;};
const init=[]; for(let i=0;i<N;i++) init.push([rnd()*200,rnd()*200,rnd()*200,rnd()*200,0.01+rnd()*0.02,rnd(),rnd(),rnd(),rnd(),rnd()*0.5,(rnd()*4)|0,(rnd()*600)|0]);
class Guest{constructor(a,id){this.x=a[0];this.y=a[1];this.tx=a[2];this.ty=a[3];this.speed=a[4];this.hunger=a[5];this.thirst=a[6];this.energy=a[7];this.happy=a[8];this.nausea=a[9];this.state=a[10];this.timer=a[11];this.id=id;this.cash=5000;this.ride=-1;this.thought=0;}}
const SH=+(variant.match(/^aos_poly(\d+)/)||[0,1])[1];
function polyMake(a,id){ // same fields, 6 different insertion orders => 6 hidden classes
  const k=id%SH, f={x:a[0],y:a[1],tx:a[2],ty:a[3],speed:a[4],hunger:a[5],thirst:a[6],energy:a[7],happy:a[8],nausea:a[9],state:a[10],timer:a[11],id,cash:5000,ride:-1,thought:0};
  const keys=Object.keys(f); const r=keys.slice(k*2).concat(keys.slice(0,k*2)); const o={}; for(const q of r) o[q]=f[q]; return o;}
function tickAoS(gs){ for(let i=0;i<gs.length;i++){ const g=gs[i];
  if(g.state!==3){ const dx=g.tx-g.x,dy=g.ty-g.y,d=Math.sqrt(dx*dx+dy*dy);
    if(d>g.speed){const m=g.speed/d; g.x+=dx*m; g.y+=dy*m;} else {const ox=g.x; g.tx=200-g.ty; g.ty=ox;} }
  g.hunger+=1e-5; if(g.hunger>1)g.hunger=0; g.thirst+=2e-5; if(g.thirst>1)g.thirst=0;
  g.energy-=1e-5; if(g.energy<0)g.energy=1; g.nausea*=0.9999;
  g.happy+=(1-g.hunger-g.thirst*0.5-g.nausea-g.happy)*0.001;
  if(--g.timer<=0){g.state=(g.state+1)&3; g.timer=600;} } }
function makeSoA(F){const s={n:N,I:Int32Array}; const names=['x','y','tx','ty','speed','hunger','thirst','energy','happy','nausea']; names.forEach((k,j)=>{s[k]=new F(N); for(let i=0;i<N;i++)s[k][i]=init[i][j];}); s.state=new Uint8Array(N); s.timer=new Int32Array(N); for(let i=0;i<N;i++){s.state[i]=init[i][10];s.timer[i]=init[i][11];} return s;}
function tickSoA(s){ const {x,y,tx,ty,speed,hunger,thirst,energy,happy,nausea,state,timer}=s; const n=x.length;
 for(let i=0;i<n;i++){
  if(state[i]!==3){ const px=x[i],py=y[i],dx=tx[i]-px,dy=ty[i]-py,d=Math.sqrt(dx*dx+dy*dy),sp=speed[i];
    if(d>sp){const m=sp/d; x[i]=px+dx*m; y[i]=py+dy*m;} else {tx[i]=200-ty[i]; ty[i]=px;} }
  let h=hunger[i]+1e-5; if(h>1)h=0; hunger[i]=h; let t=thirst[i]+2e-5; if(t>1)t=0; thirst[i]=t;
  let e=energy[i]-1e-5; if(e<0)e=1; energy[i]=e; const q=nausea[i]*0.9999; nausea[i]=q;
  happy[i]+=(1-h-t*0.5-q-happy[i])*0.001;
  if(--timer[i]<=0){state[i]=(state[i]+1)&3; timer[i]=600;} } }
// sparse scan: only read x,y (e.g. culling)
function scanAoS(gs){let c=0; for(let i=0;i<gs.length;i++){const g=gs[i]; if(g.x>50&&g.x<120&&g.y>50&&g.y<120)c++;} return c;}
function scanSoA(s){let c=0; const x=s.x,y=s.y; for(let i=0;i<x.length;i++){if(x[i]>50&&x[i]<120&&y[i]>50&&y[i]<120)c++;} return c;}
let data,tick,scan,sum;
if(variant.startsWith('aos')){ data=[];
  if(variant==='aos_mono') for(let i=0;i<N;i++) data.push(new Guest(init[i],i));
  if(variant.startsWith('aos_poly')) for(let i=0;i<N;i++) data.push(polyMake(init[i],i));
  if(variant==='aos_scattered'){ // interleave with 1KB junk, then shuffle, so array order != heap order
    const junk=[]; for(let i=0;i<N;i++){data.push(new Guest(init[i],i)); junk.push(new Array(128).fill(i));} for(let i=N-1;i>0;i--){const j=(rnd()*(i+1))|0; const t=data[i];data[i]=data[j];data[j]=t;} globalThis.junk=junk;}
  tick=()=>tickAoS(data); scan=()=>scanAoS(data); sum=()=>data.reduce((a,g)=>a+g.x+g.y+g.happy,0);
} else { data=makeSoA(variant==='soa_f32'?Float32Array:Float64Array); tick=()=>tickSoA(data); scan=()=>scanSoA(data); sum=()=>{let a=0;for(let i=0;i<N;i++)a+=data.x[i]+data.y[i]+data.happy[i];return a;}; }
const WARM=1500,R=3000; for(let i=0;i<WARM;i++){tick();scan();}
const t=new Float64Array(R),u=new Float64Array(R); let sink=0;
for(let i=0;i<R;i++){const a=performance.now();tick();t[i]=performance.now()-a;} for(let i=0;i<R;i++){const a=performance.now();sink+=scan();u[i]=performance.now()-a;}
t.sort();u.sort(); console.log(JSON.stringify({variant,n:N,med_us:+(t[R>>1]*1000).toFixed(2),p99_us:+(t[(R*0.99)|0]*1000).toFixed(2),scan_us:+(u[R>>1]*1000).toFixed(2),sum:+sum().toFixed(4),sink}));
