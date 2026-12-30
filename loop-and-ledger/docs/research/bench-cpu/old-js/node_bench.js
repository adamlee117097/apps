require('./engine.js');const os=require('os');
const med=a=>{a=[...a].sort((x,y)=>x-y);return a[a.length>>1]};
const RES=[[640,360],[960,540],[1280,720],[1920,1080]],GS=[1000,5000,10000];
const REP=+process.env.REP||7,FR=+process.env.FR||25;
console.log('node',process.version,'load',os.loadavg());
for(const[W,H]of RES)for(const g of GS){const E=Engine.create(W,H,g);const res={};
  // correctness
  E.step();for(const m in E.modes)E.modes[m]();
  E.v.fb32.set(E.v.bg32);E.dirty();E.step();
  const hs={};E.modes['cached ground + RLE 32']();E.step();E.dirty();hs.dirty=E.hash(E.v.fb32,1);
  for(const m of['key-test 32','RLE 32','cached ground + RLE 32']){E.modes[m]();hs[m]=E.hash(E.v.fb32,1)}
  for(const m of['key-test 8+pal','RLE 8+pal','cached ground + RLE 8+pal']){E.modes[m]();hs[m]=E.hash(E.v.out,0)}
  if(new Set(Object.values(hs)).size!==1)console.log('MISMATCH',W,H,g,hs);
  let st=[];
  for(const m in E.modes)for(let i=0;i<30;i++){E.step();E.modes[m]()}
  for(let r=0;r<REP;r++)for(const m in E.modes){let s=0,q=0;if(m[0]=='d'){E.modes['cached ground + RLE 32']()}for(let f=0;f<FR;f++){let t=performance.now();E.step();let u=performance.now();E.modes[m]();s+=performance.now()-u;q+=u-t}(res[m]??=[]).push(s/FR);st.push(q/FR)}
  let c=[];E.step();const dc=E.dirty();for(let r=0;r<REP*5;r++){const t=performance.now();E.expand();c.push(performance.now()-t)}
  console.log(`${W}x${H} g=${g} tiles=${E.nGround} scen=${E.nS} dirtyFrac=${dc.toFixed(2)} step+sort=${med(st).toFixed(2)} palExpand=${med(c).toFixed(2)}`);
  for(const m in res)console.log('   ',m.padEnd(44),med(res[m]).toFixed(2),'min',Math.min(...res[m]).toFixed(2));}
console.log('load',os.loadavg());
