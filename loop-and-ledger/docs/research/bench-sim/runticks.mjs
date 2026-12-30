import {execFileSync} from 'child_process';import {med} from './lib.mjs';
const modes=['movenopos','moveonly','decideall','stag16','stag64','burst64','stag64sep','stag64astar','objall','objstag64'];
for(const N of[64,128]){console.log(`\n${N}x${N} paths; us per tick: median | mean | p99 (each the median of 5 processes; range of the medians)`);
for(const m of modes){let l=m.padEnd(12);for(const G of[1000,5000,20000]){const R=[];for(let i=0;i<5;i++)R.push(JSON.parse(execFileSync('node',['ticks.mjs',N,G,m])));
 const q=k=>med(R.map(x=>x[k]));const ms=R.map(x=>x.med);l+=`  ${G}: ${q('med').toFixed(0)} | ${q('mean').toFixed(0)} | ${q('p99').toFixed(0)} (${Math.min(...ms).toFixed(0)}-${Math.max(...ms).toFixed(0)})`}console.log(l)}}
