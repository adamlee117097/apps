// node driver.js reps script -- "args1" "args2" ... : interleaves configs across reps, prints medians of every numeric leaf
const {execFileSync}=require('child_process'); const [,,reps,script,...cfg]=process.argv;
const res=new Map(cfg.map(c=>[c,[]])); for(let r=0;r<+reps;r++) for(const c of cfg) res.get(c).push(JSON.parse(execFileSync('node',[script,...c.split(' ')]).toString()));
const med=a=>{a=[...a].sort((x,y)=>x-y);return a[a.length>>1]}; const leaf=(o,p,m)=>{for(const k in o){const v=o[k];if(typeof v==='object')leaf(v,p+k+'.',m);else if(typeof v==='number')(m[p+k]??=[]).push(v);}};
for(const [c,rs] of res){const m={}; rs.forEach(r=>leaf(r,'',m)); const out={}; for(const k in m){const a=m[k]; const mm=med(a); out[k]=(Math.min(...a)===Math.max(...a))?mm:`${mm} [${Math.min(...a)}..${Math.max(...a)}]`+(a.length<+reps?` (in ${a.length}/${reps} runs)`:'');} console.log(c.padEnd(22),JSON.stringify(out));}
